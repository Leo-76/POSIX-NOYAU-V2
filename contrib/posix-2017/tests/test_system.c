#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fenv.h>
#include <ftw.h>
#include <glob.h>
#include <grp.h>
#include <pthread.h>
#include <pwd.h>
#include <search.h>
#include <semaphore.h>
#include <setjmp.h>
#include <signal.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>
#include "p17.h"
#undef setjmp
#undef sigsetjmp
P(open) P(write) P(read) P(close) P(lseek) P(stat) P(mkdir) P(rmdir) P(unlink) P(mkdtemp) P(opendir) P(readdir) P(closedir)
P(glob) P(globfree) P(nftw) P(scandir) P(alphasort) P(realpath) P(getcwd) P(sigaction) P(sigemptyset) P(sigaddset) P(sigismember)
P(sigprocmask) P(raise) P(sigpending) P(sigwait) P(fork) P(waitpid) P(system) P(posix_spawnp) P(pipe) P(getpid) P(getpwuid) P(getgrgid)
P(sem_open) P(sem_close) P(sem_unlink) P(sem_post) P(sem_wait) P(sem_trywait) P(sem_getvalue) P(sem_init) P(pthread_once)
P(tsearch) P(tfind) P(tdelete) P(hcreate) P(hsearch) P(fegetround) P(fesetround) P(longjmp) P(siglongjmp) P(getenv) P(setenv) P(unsetenv)
extern int p17__setjmp(jmp_buf); extern int p17___sigsetjmp(sigjmp_buf, int);
extern int p17_posix_spawn_file_actions_init(posix_spawn_file_actions_t *);
P(posix_spawn_file_actions_adddup2) P(posix_spawn_file_actions_addclose) P(posix_spawn_file_actions_destroy)

static volatile sig_atomic_t got;
static void handler(int s) { got = s; }
static int files, dirs;
static int count(const char *p, const struct stat *s, int t, struct FTW *f) { (void)p; (void)s; (void)f; if (t == FTW_F) files++; if (t == FTW_DP) dirs++; return 0; }
static int inits; static void init(void) { inits++; }
static int cmp(const void *a, const void *b) { return strcmp(a, b); }

int main(void) {
    char dir[] = "/tmp/p17XXXXXX", p[256];
    CHECK(p17_mkdtemp(dir) != NULL, "mkdtemp");
    const char *names[] = {"b.c", "a.c", "x.h", ".hid"};
    for (int i = 0; i < 4; i++) {
        snprintf(p, sizeof p, "%s/%s", dir, names[i]);
        int fd = p17_open(p, O_CREAT | O_WRONLY, 0640);
        CHECK(fd >= 0 && p17_write(fd, "data", 4) == 4 && !p17_close(fd), "create %s", p);
    }
    struct stat st; CHECK(!p17_stat(p, &st) && st.st_size == 4 && (st.st_mode & 0777) == 0640, "stat");
    errno = 0; CHECK(p17_open("/nonexistent/x", O_RDONLY) == -1 && errno == ENOENT, "errno");
    glob_t g; snprintf(p, sizeof p, "%s/*.c", dir);
    CHECK(!p17_glob(p, 0, NULL, &g) && g.gl_pathc == 2 && strstr(g.gl_pathv[0], "/a.c") && !g.gl_pathv[2], "glob"); p17_globfree(&g);
    snprintf(p, sizeof p, "%s/*.zz", dir); CHECK(p17_glob(p, 0, NULL, &g) == GLOB_NOMATCH, "nomatch");
    DIR *d = p17_opendir(dir); int n = 0; while (p17_readdir(d)) n++; p17_closedir(d); CHECK(n == 6, "readdir %d", n);
    struct dirent **list; int c = p17_scandir(dir, &list, NULL, p17_alphasort); CHECK(c == 6, "scandir %d", c);
    CHECK(!p17_nftw(dir, count, 10, FTW_DEPTH | FTW_PHYS) && files == 4 && dirs == 1, "nftw %d %d", files, dirs);
    char cwd[512], real[4096], mine[4096]; CHECK(p17_getcwd(cwd, sizeof cwd) != NULL, "getcwd");
    snprintf(p, sizeof p, "%s/../%s/./a.c", dir, strrchr(dir, '/') + 1);
    CHECK(realpath(p, real) && p17_realpath(p, mine) && !strcmp(real, mine), "realpath %s %s", real, mine);
    CHECK(p17_realpath("/proc/self/exe", mine) && realpath("/proc/self/exe", real) && !strcmp(real, mine), "realpath link");
    for (int i = 0; i < 4; i++) { snprintf(p, sizeof p, "%s/%s", dir, names[i]); CHECK(!p17_unlink(p), "unlink"); }
    CHECK(!p17_rmdir(dir), "rmdir");

    struct sigaction sa = {0}; sa.sa_handler = handler; p17_sigemptyset(&sa.sa_mask);
    CHECK(!p17_sigaction(SIGUSR1, &sa, NULL) && !p17_raise(SIGUSR1) && got == SIGUSR1, "signal delivery and return");
    sigset_t set, pend; int sig; p17_sigemptyset(&set); p17_sigaddset(&set, SIGUSR2);
    p17_sigprocmask(SIG_BLOCK, &set, NULL); p17_raise(SIGUSR2); p17_sigpending(&pend);
    CHECK(p17_sigismember(&pend, SIGUSR2) == 1 && !p17_sigwait(&set, &sig) && sig == SIGUSR2, "sigwait");

    int pfd[2]; CHECK(!p17_pipe(pfd), "pipe");
    pid_t child = p17_fork(); if (!child) { p17_write(pfd[1], "hi", 2); _exit(7); }
    int status; char buf[64] = {0};
    CHECK(p17_waitpid(child, &status, 0) == child && WEXITSTATUS(status) == 7 && p17_read(pfd[0], buf, 2) == 2 && !strcmp(buf, "hi"), "fork");
    status = p17_system("exit 3"); CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 3, "system %d", status);
    posix_spawn_file_actions_t fa; p17_posix_spawn_file_actions_init(&fa);
    p17_posix_spawn_file_actions_adddup2(&fa, pfd[1], 1); p17_posix_spawn_file_actions_addclose(&fa, pfd[0]);
    char *argv[] = {"echo", "spawned", NULL}; extern char **environ;
    CHECK(!p17_posix_spawnp(&child, "echo", &fa, NULL, argv, environ), "spawn");
    p17_waitpid(child, &status, 0); memset(buf, 0, sizeof buf); CHECK(p17_read(pfd[0], buf, 63) == 8 && !strcmp(buf, "spawned\n"), "spawn output %s", buf);
    CHECK(p17_posix_spawnp(&child, "no-such-program-p17", NULL, NULL, argv, environ) == ENOENT, "spawn failure");
    p17_posix_spawn_file_actions_destroy(&fa);

    struct passwd *pw = p17_getpwuid(0); CHECK(pw && !strcmp(pw->pw_name, "root") && !strcmp(pw->pw_dir, "/root"), "getpwuid");
    struct group *gr = p17_getgrgid(0); CHECK(gr && !strcmp(gr->gr_name, "root"), "getgrgid");

    char sname[64]; snprintf(sname, sizeof sname, "/p17test%ld", (long)p17_getpid());
    sem_t *s = p17_sem_open(sname, O_CREAT | O_EXCL, 0600, 1u); CHECK(s != SEM_FAILED, "sem_open");
    int v; CHECK(!p17_sem_wait(s) && p17_sem_trywait(s) == -1 && errno == EAGAIN, "sem count");
    child = p17_fork(); if (!child) { usleep(20000); p17_sem_post(s); _exit(0); }
    CHECK(!p17_sem_wait(s), "cross-process wake"); p17_waitpid(child, &status, 0);
    p17_sem_getvalue(s, &v); CHECK(v == 0, "value"); p17_sem_close(s); CHECK(!p17_sem_unlink(sname), "unlink");
    pthread_once_t once = PTHREAD_ONCE_INIT; p17_pthread_once(&once, init); p17_pthread_once(&once, init); CHECK(inits == 1, "once");

    void *root = NULL; static char keys[500][8];
    for (int i = 0; i < 500; i++) { snprintf(keys[i], 8, "k%d", (i * 37) % 500); p17_tsearch(keys[i], &root, cmp); }
    for (int i = 0; i < 500; i += 2) p17_tdelete(keys[i], &root, cmp);
    for (int i = 0; i < 500; i++) CHECK(!p17_tfind(keys[i], &root, cmp) == !(i & 1), "tree %d", i);
    CHECK(p17_hcreate(100), "hcreate"); p17_hsearch((ENTRY){"k", "v"}, ENTER);
    ENTRY *e = p17_hsearch((ENTRY){"k", 0}, FIND); CHECK(e && !strcmp(e->data, "v") && !p17_hsearch((ENTRY){"z", 0}, FIND), "hsearch");

    jmp_buf env; volatile int step = 0; int r = p17__setjmp(env);
    if (!r) { step = 1; p17_longjmp(env, 5); }
    CHECK(r == 5 && step == 1, "setjmp %d", r);
    sigjmp_buf senv; sigset_t cur; p17_sigemptyset(&set); p17_sigprocmask(SIG_SETMASK, &set, NULL);
    r = p17___sigsetjmp(senv, 1);
    if (!r) { p17_sigaddset(&set, SIGHUP); p17_sigprocmask(SIG_BLOCK, &set, NULL); p17_siglongjmp(senv, 0); }
    p17_sigprocmask(SIG_BLOCK, NULL, &cur); CHECK(r == 1 && p17_sigismember(&cur, SIGHUP) == 0, "sigsetjmp restores mask");
    p17_fesetround(FE_UPWARD); CHECK(p17_fegetround() == FE_UPWARD && fegetround() == FE_UPWARD, "fenv"); p17_fesetround(FE_TONEAREST);
    CHECK(!p17_setenv("P17X", "1", 1) && !strcmp(p17_getenv("P17X"), "1") && !p17_setenv("P17X", "2", 0) && !strcmp(p17_getenv("P17X"), "1"), "env");
    p17_unsetenv("P17X"); CHECK(!p17_getenv("P17X"), "unsetenv");
    DONE();
}
