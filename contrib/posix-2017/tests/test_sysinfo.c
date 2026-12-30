#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/statvfs.h>
#include <sys/wait.h>
#include <unistd.h>
#include <utmpx.h>
#include "p17.h"
P(sysconf) P(pathconf) P(fpathconf) P(confstr) P(statvfs) P(fstatvfs) P(getlogin_r) P(setutxent) P(getutxent) P(endutxent) P(lockf)

int main(void) {
    static const int sc[] = {_SC_ARG_MAX, _SC_CHILD_MAX, _SC_OPEN_MAX, _SC_CLK_TCK, _SC_NGROUPS_MAX, _SC_PAGESIZE, _SC_PHYS_PAGES, _SC_NPROCESSORS_CONF,
        _SC_NPROCESSORS_ONLN, _SC_STREAM_MAX, _SC_VERSION, _SC_2_VERSION, _SC_XOPEN_VERSION, _SC_JOB_CONTROL, _SC_SAVED_IDS, _SC_REALTIME_SIGNALS, _SC_TIMERS,
        _SC_ASYNCHRONOUS_IO, _SC_FSYNC, _SC_MAPPED_FILES, _SC_SEMAPHORES, _SC_THREADS, _SC_BARRIERS, _SC_MONOTONIC_CLOCK, _SC_IPV6, _SC_LINE_MAX, _SC_RE_DUP_MAX,
        _SC_IOV_MAX, _SC_LOGIN_NAME_MAX, _SC_TTY_NAME_MAX, _SC_HOST_NAME_MAX, _SC_SEM_VALUE_MAX, _SC_MQ_PRIO_MAX, _SC_RTSIG_MAX, _SC_SIGQUEUE_MAX,
        _SC_BC_BASE_MAX, _SC_BC_DIM_MAX, _SC_BC_SCALE_MAX, _SC_BC_STRING_MAX, _SC_COLL_WEIGHTS_MAX, _SC_EXPR_NEST_MAX, _SC_THREAD_KEYS_MAX,
        _SC_GETPW_R_SIZE_MAX, _SC_GETGR_R_SIZE_MAX, _SC_DELAYTIMER_MAX, _SC_THREAD_DESTRUCTOR_ITERATIONS};
    for (size_t i = 0; i < sizeof sc / sizeof *sc; i++) CHECK(sysconf(sc[i]) == p17_sysconf(sc[i]), "sysconf(%d): %ld / %ld", sc[i], sysconf(sc[i]), p17_sysconf(sc[i]));
    errno = 0; CHECK(p17_sysconf(-5) == -1 && errno == EINVAL, "sysconf invalid");
    static const int pc[] = {_PC_LINK_MAX, _PC_MAX_CANON, _PC_MAX_INPUT, _PC_NAME_MAX, _PC_PATH_MAX, _PC_PIPE_BUF, _PC_CHOWN_RESTRICTED, _PC_NO_TRUNC, _PC_VDISABLE, _PC_FILESIZEBITS, _PC_2_SYMLINKS};
    const char *paths[] = {"/", "/tmp", "/proc", "."};
    for (int k = 0; k < 4; k++)
        for (size_t i = 0; i < sizeof pc / sizeof *pc; i++) {
            if (pc[i] != _PC_LINK_MAX && pc[i] != _PC_FILESIZEBITS) CHECK(pathconf(paths[k], pc[i]) == p17_pathconf(paths[k], pc[i]), "pathconf(%s,%d): %ld / %ld", paths[k], pc[i], pathconf(paths[k], pc[i]), p17_pathconf(paths[k], pc[i]));
        }
    CHECK(p17_fpathconf(1, _PC_PIPE_BUF) == 4096 && p17_fpathconf(999, _PC_PIPE_BUF) == -1, "fpathconf");
    char a[100], b[100];
    CHECK(confstr(_CS_PATH, a, sizeof a) == p17_confstr(_CS_PATH, b, sizeof b) && !strcmp(a, b), "confstr %s %s", a, b);
    CHECK(p17_confstr(_CS_PATH, a, 3) == 14 && !strcmp(a, "/b"), "confstr truncation");
    for (int k = 0; k < 4; k++) {
        struct statvfs x, y;
        CHECK(!statvfs(paths[k], &x) && !p17_statvfs(paths[k], &y), "statvfs %s", paths[k]);
        CHECK(x.f_bsize == y.f_bsize && x.f_frsize == y.f_frsize && x.f_blocks == y.f_blocks && x.f_files == y.f_files && x.f_fsid == y.f_fsid && x.f_namemax == y.f_namemax && x.f_flag == y.f_flag,
              "statvfs %s: flag %lx %lx", paths[k], x.f_flag, y.f_flag);
    }
    char l1[64] = "", l2[64] = "";
    int r1 = getlogin_r(l1, sizeof l1), r2 = p17_getlogin_r(l2, sizeof l2);
    CHECK(!r1 == !r2 && !strcmp(l1, l2), "getlogin_r %d %s / %d %s", r1, l1, r2, l2);
    setutxent(); p17_setutxent();
    struct utmpx *u, *v;
    do {
        u = getutxent(); struct utmpx copy; if (u) copy = *u;
        v = p17_getutxent();
        CHECK(!u == !v && (!u || (copy.ut_type == v->ut_type && copy.ut_pid == v->ut_pid && !strncmp(copy.ut_line, v->ut_line, sizeof copy.ut_line))), "getutxent");
    } while (u && v);
    endutxent(); p17_endutxent();
    int fd = open("build/test/lock", O_RDWR | O_CREAT, 0600);
    CHECK(!p17_lockf(fd, F_TLOCK, 10) && !p17_lockf(fd, F_TEST, 10), "lockf");
    pid_t pid = fork();
    if (!pid) _exit(p17_lockf(fd, F_TEST, 10) == -1 && errno == EACCES && p17_lockf(fd, F_TLOCK, 5) == -1 ? 0 : 1);
    int st; waitpid(pid, &st, 0);
    CHECK(st == 0, "lockf seen from another process");
    CHECK(!p17_lockf(fd, F_ULOCK, 10), "unlock");
    DONE();
}
