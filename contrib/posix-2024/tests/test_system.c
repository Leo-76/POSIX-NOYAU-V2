/* Processes, spawn and system interfaces. */
#include "px_ipc.h"
#include "px_mqueue.h"
#include "px_netif.h"
#include "px_process.h"
#include "px_sched.h"
#include "px_spawn.h"
#include "px_system.h"
#include "px_utmpx.h"
#include <errno.h>
#include <fcntl.h>
#include <net/if.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

extern const char *px_utmpx_path;
extern char **environ;

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 30) \
        printf("FAIL %s:%d: %s (errno %d)\n", __FILE__, __LINE__, #cond, errno); \
} while (0)

static char dir[] = "/tmp/px-test-XXXXXX";

static int status_of(pid_t pid)
{
    int status = -1;

    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

/* runs argv with stdout captured in out */
static int spawn_capture(char *const argv[], const px_posix_spawnattr_t *attr, const char *cwd, char *out, size_t size)
{
    px_posix_spawn_file_actions_t a;
    int fds[2], status, error;
    pid_t pid;
    ssize_t n, used = 0;

    if (pipe(fds) != 0)
        return -1;
    px_posix_spawn_file_actions_init(&a);
    if (cwd != NULL)
        px_posix_spawn_file_actions_addchdir(&a, cwd);
    px_posix_spawn_file_actions_addclose(&a, fds[0]);
    px_posix_spawn_file_actions_adddup2(&a, fds[1], 1);
    px_posix_spawn_file_actions_addopen(&a, 0, "/dev/null", O_RDONLY, 0);
    px_posix_spawn_file_actions_addclose(&a, fds[1]);
    error = px_posix_spawnp(&pid, argv[0], &a, attr, argv, environ);
    px_posix_spawn_file_actions_destroy(&a);
    close(fds[1]);
    while (error == 0 && (n = read(fds[0], out + used, size - 1 - (size_t)used)) > 0)
        used += n;
    out[used] = '\0';
    close(fds[0]);
    if (error != 0)
        return 1000 + error;
    status = status_of(pid);
    return status;
}

static void test_spawn(void)
{
    char out[256];

    CHECK(spawn_capture((char *[]){"echo", "salut", NULL}, NULL, NULL, out, sizeof out) == 0 && strcmp(out, "salut\n") == 0);
    CHECK(spawn_capture((char *[]){"pwd", NULL}, NULL, "/usr", out, sizeof out) == 0 && strcmp(out, "/usr\n") == 0);
    CHECK(spawn_capture((char *[]){"px-no-such-program", NULL}, NULL, NULL, out, sizeof out) == 1000 + ENOENT);
    CHECK(spawn_capture((char *[]){"cat", NULL}, NULL, NULL, out, sizeof out) == 0 && out[0] == '\0');

    px_posix_spawnattr_t attr;
    pid_t pid;
    short flags;
    sigset_t set;

    px_posix_spawnattr_init(&attr);
    CHECK(px_posix_spawnattr_setflags(&attr, 0x4000) == EINVAL);
    CHECK(px_posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETPGROUP | POSIX_SPAWN_SETSIGMASK) == 0);
    CHECK(px_posix_spawnattr_getflags(&attr, &flags) == 0 && flags == (POSIX_SPAWN_SETPGROUP | POSIX_SPAWN_SETSIGMASK));
    sigemptyset(&set);
    sigaddset(&set, SIGTERM);
    px_posix_spawnattr_setsigmask(&attr, &set);
    CHECK(px_posix_spawn(&pid, "/bin/sleep", NULL, &attr, (char *[]){"sleep", "0.3", NULL}, environ) == 0);
    CHECK(getpgid(pid) == pid);
    kill(pid, SIGTERM);                 /* blocked in the child: it must still exit normally */
    CHECK(status_of(pid) == 0);
    CHECK(px_posix_spawn(&pid, "/px/none", NULL, NULL, (char *[]){"x", NULL}, environ) == ENOENT);
    px_posix_spawnattr_destroy(&attr);
}

static int atfork_log;
static void on_prepare(void) { atfork_log = 1; }
static void on_parent(void) { atfork_log += 10; }
static void on_child(void) { atfork_log += 100; }

static void test_process(void)
{
    char buf[64], mine[64];
    long id;

    CHECK(px_pthread_atfork(on_prepare, on_parent, on_child) == 0);
    pid_t pid = px_fork();
    if (pid == 0)
        _exit(atfork_log == 101 ? 7 : 1);
    CHECK(pid > 0 && status_of(pid) == 7 && atfork_log == 11);
    pid = px__Fork();
    if (pid == 0)
        _exit(5);
    CHECK(status_of(pid) == 5);

    static const int names[] = {_SC_CHILD_MAX, _SC_OPEN_MAX, _SC_CLK_TCK, _SC_PAGESIZE, _SC_NGROUPS_MAX,
        _SC_HOST_NAME_MAX, _SC_LOGIN_NAME_MAX, _SC_TTY_NAME_MAX, _SC_LINE_MAX, _SC_RE_DUP_MAX, _SC_IOV_MAX,
        _SC_JOB_CONTROL, _SC_SAVED_IDS, _SC_NPROCESSORS_ONLN, _SC_PHYS_PAGES, _SC_STREAM_MAX};
    for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
        CHECK(px_sysconf(names[i]) == sysconf(names[i]));
        if (px_sysconf(names[i]) != sysconf(names[i]))
            printf("  sysconf %d: %ld / %ld\n", names[i], px_sysconf(names[i]), sysconf(names[i]));
    }
    errno = 0;
    CHECK(px_sysconf(-5) == -1 && errno == EINVAL);
    static const int limits[] = {_PC_NAME_MAX, _PC_PATH_MAX, _PC_PIPE_BUF, _PC_MAX_CANON, _PC_NO_TRUNC,
        _PC_CHOWN_RESTRICTED, _PC_VDISABLE};
    for (size_t i = 0; i < sizeof limits / sizeof *limits; i++)
        CHECK(px_pathconf("/", limits[i]) == pathconf("/", limits[i]));
    CHECK(px_pathconf("/px/none", _PC_NAME_MAX) == -1 && errno == ENOENT);
    CHECK(px_confstr(_CS_PATH, buf, sizeof buf) == confstr(_CS_PATH, mine, sizeof mine) && strcmp(buf, mine) == 0);
    CHECK(px_confstr(_CS_PATH, buf, 3) > 3 && strlen(buf) == 2);
    id = px_gethostid();
    CHECK(id == 0 || (int)id == (int)gethostid());

    CHECK(px_setuid(getuid()) == 0 && px_setgid(getgid()) == 0 && px_seteuid(geteuid()) == 0 && px_setegid(getegid()) == 0);
    CHECK(px_setreuid((uid_t)-1, (uid_t)-1) == 0 && px_setregid((gid_t)-1, (gid_t)-1) == 0);
    CHECK(px_setresuid((uid_t)-1, (uid_t)-1, (uid_t)-1) == 0 && px_setresgid((gid_t)-1, (gid_t)-1, (gid_t)-1) == 0);
    if (getuid() != 0)
        CHECK(px_setuid(0) == -1 && errno == EPERM);
    int e = px_getlogin_r(buf, sizeof buf);
    CHECK(e == 0 || e == ENXIO);
}

static void test_sched(void)
{
    struct sched_param p;
    struct timespec ts;

    CHECK(px_sched_yield() == 0);
    CHECK(px_sched_getscheduler(0) == sched_getscheduler(0));
    CHECK(px_sched_get_priority_max(SCHED_FIFO) == sched_get_priority_max(SCHED_FIFO));
    CHECK(px_sched_get_priority_min(SCHED_RR) == sched_get_priority_min(SCHED_RR));
    CHECK(px_sched_getparam(0, &p) == 0 && p.sched_priority == 0);
    CHECK(px_sched_setparam(0, &p) == 0 && px_sched_setscheduler(0, SCHED_OTHER, &p) >= 0);
    CHECK(px_sched_rr_get_interval(0, &ts) == 0);
}

static void test_system(void)
{
    struct utsname a, b;
    struct statvfs v, w;
    struct rlimit r, s;
    struct rusage usage;
    struct tms tms;
    int fds[2];

    CHECK(px_uname(&a) == 0 && uname(&b) == 0 && strcmp(a.release, b.release) == 0 && strcmp(a.nodename, b.nodename) == 0);
    CHECK(px_statvfs("/", &v) == 0 && statvfs("/", &w) == 0);
    CHECK(v.f_bsize == w.f_bsize && v.f_blocks == w.f_blocks && v.f_files == w.f_files && v.f_namemax == w.f_namemax
          && v.f_frsize == w.f_frsize && v.f_fsid == w.f_fsid && v.f_flag == w.f_flag);
    CHECK(px_getrlimit(RLIMIT_NOFILE, &r) == 0 && getrlimit(RLIMIT_NOFILE, &s) == 0 && r.rlim_cur == s.rlim_cur);
    CHECK(px_setrlimit(RLIMIT_NOFILE, &r) == 0);
    CHECK(px_getrusage(RUSAGE_SELF, &usage) == 0 && usage.ru_maxrss > 0);
    errno = 0;
    CHECK(px_getpriority(PRIO_PROCESS, 0) == getpriority(PRIO_PROCESS, 0));
    CHECK(px_setpriority(PRIO_PROCESS, 0, getpriority(PRIO_PROCESS, 0)) == 0);
    CHECK(px_times(&tms) != (clock_t)-1);

    char path[256];
    snprintf(path, sizeof path, "%s/f", dir);
    close(open(path, O_CREAT | O_WRONLY, 0600));
    CHECK(px_utimes(path, (struct timeval[2]){{1000, 0}, {2000, 500000}}) == 0);
    struct stat st;
    CHECK(stat(path, &st) == 0 && st.st_atime == 1000 && st.st_mtime == 2000 && st.st_mtim.tv_nsec == 500000000);
    CHECK(px_utimes(path, (struct timeval[2]){{0, 2000000}, {0, 0}}) == -1 && errno == EINVAL);
    CHECK(px_utimes(path, NULL) == 0);

    CHECK(pipe(fds) == 0);
    fd_set set;
    px_FD_ZERO(&set);
    CHECK(!px_FD_ISSET(fds[0], &set));
    px_FD_SET(fds[0], &set);
    CHECK(px_FD_ISSET(fds[0], &set) && FD_ISSET(fds[0], &set));
    CHECK(px_select(fds[0] + 1, &set, NULL, NULL, &(struct timeval){0, 1000}) == 0 && !px_FD_ISSET(fds[0], &set));
    struct iovec out[2] = {{"ab", 2}, {"cde", 3}};
    char x[3], y[8];
    CHECK(px_writev(fds[1], out, 2) == 5);
    px_FD_SET(fds[0], &set);
    CHECK(px_pselect(fds[0] + 1, &set, NULL, NULL, &(struct timespec){1, 0}, NULL) == 1);
    px_FD_CLR(fds[0], &set);
    CHECK(!px_FD_ISSET(fds[0], &set));
    struct iovec in[2] = {{x, 3}, {y, 8}};
    CHECK(px_readv(fds[0], in, 2) == 5 && memcmp(x, "abc", 3) == 0 && memcmp(y, "de", 2) == 0);
    close(fds[0]);
    close(fds[1]);
}

static void test_ipc(void)
{
    struct { long type; char text[16]; } msg = {3, "bonjour"}, got;

    CHECK(px_ftok(dir, 'x') == ftok(dir, 'x') && px_ftok("/px/none", 1) == -1);
    int q = px_msgget(IPC_PRIVATE, 0600);
    CHECK(q >= 0);
    if (q >= 0) {
        struct msqid_ds info;
        CHECK(px_msgsnd(q, &msg, 8, 0) == 0);
        CHECK(px_msgctl(q, IPC_STAT, &info) == 0 && info.msg_qnum == 1);
        CHECK(px_msgrcv(q, &got, sizeof got.text, 3, IPC_NOWAIT) == 8 && strcmp(got.text, "bonjour") == 0);
        CHECK(px_msgctl(q, IPC_RMID, NULL) == 0);
    }
    int s = px_semget(IPC_PRIVATE, 2, 0600);
    CHECK(s >= 0);
    if (s >= 0) {
        struct sembuf take = {0, -2, IPC_NOWAIT};
        CHECK(px_semctl(s, 0, SETVAL, 3) == 0 && px_semctl(s, 0, GETVAL) == 3);
        CHECK(px_semop(s, &take, 1) == 0 && px_semctl(s, 0, GETVAL) == 1);
        CHECK(px_semop(s, &take, 1) == -1 && errno == EAGAIN);
        CHECK(px_semctl(s, 0, IPC_RMID) == 0);
    }
    int m = px_shmget(IPC_PRIVATE, 4096, 0600);
    CHECK(m >= 0);
    if (m >= 0) {
        char *p = px_shmat(m, NULL, 0);
        struct shmid_ds info;
        CHECK(p != (void *)-1);
        strcpy(p, "partage");
        CHECK(px_shmctl(m, IPC_STAT, &info) == 0 && info.shm_nattch == 1 && info.shm_segsz == 4096);
        CHECK(px_shmdt(p) == 0 && px_shmctl(m, IPC_RMID, NULL) == 0);
    }
}

static void test_mqueue(void)
{
    char name[64], buf[64];
    struct mq_attr attr = {.mq_maxmsg = 4, .mq_msgsize = 64}, got;
    unsigned priority;
    struct timespec past = {0, 0};

    snprintf(name, sizeof name, "/px-test-%d", (int)getpid());
    CHECK(px_mq_open("sans-barre", O_RDONLY) == (mqd_t)-1 && errno == EINVAL);
    mqd_t q = px_mq_open(name, O_CREAT | O_EXCL | O_RDWR, 0600, &attr);
    if (q == (mqd_t)-1 && (errno == ENOSYS || errno == EACCES)) {
        puts("test_system: message queues unavailable, skipped");
        return;
    }
    CHECK(q != (mqd_t)-1);
    CHECK(px_mq_send(q, "bas", 4, 1) == 0 && px_mq_send(q, "haut", 5, 9) == 0);
    CHECK(px_mq_getattr(q, &got) == 0 && got.mq_curmsgs == 2 && got.mq_msgsize == 64);
    CHECK(px_mq_receive(q, buf, sizeof buf, &priority) == 5 && priority == 9 && strcmp(buf, "haut") == 0);
    CHECK(px_mq_receive(q, buf, sizeof buf, NULL) == 4 && strcmp(buf, "bas") == 0);
    CHECK(px_mq_timedreceive(q, buf, sizeof buf, NULL, &past) == -1 && errno == ETIMEDOUT);
    got.mq_flags = O_NONBLOCK;
    CHECK(px_mq_setattr(q, &got, NULL) == 0 && px_mq_receive(q, buf, sizeof buf, NULL) == -1 && errno == EAGAIN);
    CHECK(px_mq_notify(q, NULL) == 0);
    CHECK(px_mq_close(q) == 0 && px_mq_unlink(name) == 0 && px_mq_unlink(name) == -1 && errno == ENOENT);
}

static void test_netif_utmpx(void)
{
    char name[IF_NAMESIZE], path[256];

    CHECK(px_if_nametoindex("lo") == if_nametoindex("lo") && px_if_nametoindex("px-none0") == 0);
    CHECK(px_if_indextoname(if_nametoindex("lo"), name) != NULL && strcmp(name, "lo") == 0);
    CHECK(px_if_indextoname(999999, name) == NULL && errno == ENXIO);
    struct if_nameindex *list = px_if_nameindex();
    int found = 0;
    CHECK(list != NULL);
    for (struct if_nameindex *p = list; p != NULL && p->if_index != 0; p++)
        if (strcmp(p->if_name, "lo") == 0)
            found = 1;
    CHECK(found);
    px_if_freenameindex(list);

    snprintf(path, sizeof path, "%s/utmp", dir);
    close(open(path, O_CREAT | O_WRONLY, 0600));
    px_utmpx_path = path;
    struct utmpx u = {.ut_type = USER_PROCESS, .ut_pid = 42}, key = {0};
    memcpy(u.ut_id, "t1", 2);
    strcpy(u.ut_line, "pts/9");
    strcpy(u.ut_user, "moi");
    CHECK(px_pututxline(&u) != NULL);
    memcpy(u.ut_id, "t2", 2);
    strcpy(u.ut_line, "pts/10");
    CHECK(px_pututxline(&u) != NULL);
    u.ut_type = DEAD_PROCESS;
    CHECK(px_pututxline(&u) != NULL);       /* replaces t2 */
    struct stat st;
    CHECK(stat(path, &st) == 0 && st.st_size == 2 * sizeof u);
    px_setutxent();
    key.ut_type = USER_PROCESS;
    memcpy(key.ut_id, "t2", 2);
    struct utmpx *e = px_getutxid(&key);
    CHECK(e != NULL && e->ut_type == DEAD_PROCESS);
    px_setutxent();
    strcpy(key.ut_line, "pts/9");
    e = px_getutxline(&key);
    CHECK(e != NULL && strcmp(e->ut_user, "moi") == 0);
    CHECK(px_getutxline(&(struct utmpx){.ut_line = "none"}) == NULL);
    px_endutxent();
}

int main(void)
{
    char cmd[128];

    if (mkdtemp(dir) == NULL)
        return 1;
    test_spawn();
    test_process();
    test_sched();
    test_system();
    test_ipc();
    test_mqueue();
    test_netif_utmpx();
    snprintf(cmd, sizeof cmd, "rm -rf %s", dir);
    if (system(cmd) != 0)
        failures++;
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
