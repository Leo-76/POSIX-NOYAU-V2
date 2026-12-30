/* Process, file and system interfaces that need more than a bare system call. */
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <mqueue.h>
#include <sched.h>
#include <signal.h>
#include <spawn.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/ipc.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <sys/sem.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <ulimit.h>
#include <unistd.h>
#include <utime.h>

extern char **environ;
#define TMPFILE_FLAG 020000000      /* O_TMPFILE bit, Linux x86-64 */

int openat(int d, const char *p, int f, ...) {
    va_list ap; va_start(ap, f);
    mode_t m = (f & (O_CREAT | TMPFILE_FLAG)) ? va_arg(ap, mode_t) : 0;
    va_end(ap);
    return (int)syscall(SYS_openat, d, p, f, m);
}
int open(const char *p, int f, ...) {
    va_list ap; va_start(ap, f);
    mode_t m = (f & (O_CREAT | TMPFILE_FLAG)) ? va_arg(ap, mode_t) : 0;
    va_end(ap);
    return (int)syscall(SYS_openat, AT_FDCWD, p, f, m);
}
int creat(const char *p, mode_t m) { return open(p, O_WRONLY | O_CREAT | O_TRUNC, m); }
int fcntl(int fd, int cmd, ...) {
    va_list ap; va_start(ap, cmd);
    long a = va_arg(ap, long);
    va_end(ap);
    if (cmd == F_GETOWN) {             /* a negative process group is not an error */
        struct { int type, pid; } o;
        if (syscall(SYS_fcntl, fd, 16 /* F_GETOWN_EX */, &o) < 0) return -1;
        return o.type == 2 /* process group */ ? -o.pid : o.pid;
    }
    return (int)syscall(SYS_fcntl, fd, cmd, a);
}
int ioctl(int fd, unsigned long req, ...) {
    va_list ap; va_start(ap, req);
    void *a = va_arg(ap, void *);
    va_end(ap);
    return (int)syscall(SYS_ioctl, fd, req, a);
}
int mkfifo(const char *p, mode_t m) { return mknod(p, m | S_IFIFO, 0); }
int mkfifoat(int d, const char *p, mode_t m) { return mknodat(d, p, m | S_IFIFO, 0); }
int fchmodat(int d, const char *p, mode_t m, int flags) {
    if (flags) {
        if (flags != AT_SYMLINK_NOFOLLOW) { errno = EINVAL; return -1; }
        struct stat st;
        if (fstatat(d, p, &st, flags)) return -1;
        if (S_ISLNK(st.st_mode)) { errno = EOPNOTSUPP; return -1; }
    }
    return (int)syscall(SYS_fchmodat, d, p, m);
}
int utimes(const char *p, const struct timeval t[2]) {
    struct timespec s[2];
    for (int i = 0; t && i < 2; i++) {
        if (t[i].tv_usec < 0 || t[i].tv_usec >= 1000000) { errno = EINVAL; return -1; }
        s[i].tv_sec = t[i].tv_sec; s[i].tv_nsec = t[i].tv_usec * 1000;
    }
    return utimensat(AT_FDCWD, p, t ? s : NULL, 0);
}
int utime(const char *p, const struct utimbuf *u) {
    struct timespec s[2] = {{0}};
    if (u) s[0].tv_sec = u->actime, s[1].tv_sec = u->modtime;
    return utimensat(AT_FDCWD, p, u ? s : NULL, 0);
}
int getpriority(int which, id_t who) {
    long r = syscall(SYS_getpriority, which, who);
    return r < 0 ? -1 : (int)(20 - r);
}
int nice(int inc) {
    errno = 0;
    int old = getpriority(PRIO_PROCESS, 0);
    if (old == -1 && errno) return -1;
    long v = (long)old + inc;
    if (v > 19) v = 19;
    if (v < -20) v = -20;
    if (setpriority(PRIO_PROCESS, 0, (int)v)) { if (errno == EACCES) errno = EPERM; return -1; }
    return getpriority(PRIO_PROCESS, 0);
}
long ulimit(int cmd, ...) {
    struct rlimit r;
    if (getrlimit(RLIMIT_FSIZE, &r)) return -1;
    if (cmd == UL_GETFSIZE) return r.rlim_cur == RLIM_INFINITY ? LONG_MAX : (long)(r.rlim_cur / 512);
    if (cmd == UL_SETFSIZE) {
        va_list ap; va_start(ap, cmd);
        long n = va_arg(ap, long);
        va_end(ap);
        r.rlim_cur = r.rlim_max = (rlim_t)n * 512;
        return setrlimit(RLIMIT_FSIZE, &r) ? -1 : n;
    }
    errno = EINVAL;
    return -1;
}

pid_t wait(int *s) { return waitpid(-1, s, 0); }
int waitid(idtype_t t, id_t id, siginfo_t *si, int opt) { return (int)syscall(SYS_waitid, t, id, si, opt, NULL); }
time_t time(time_t *t) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    if (t) *t = ts.tv_sec;
    return ts.tv_sec;
}
clock_t clock(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts)) return (clock_t)-1;
    return ts.tv_sec * CLOCKS_PER_SEC + ts.tv_nsec / (1000000000 / CLOCKS_PER_SEC);
}
int gettimeofday(struct timeval *restrict tv, void *restrict z) { return (int)syscall(SYS_gettimeofday, tv, z); }
int clock_nanosleep(clockid_t c, int f, const struct timespec *r, struct timespec *m) {
    int saved = errno, ret = syscall(SYS_clock_nanosleep, c, f, r, m) ? errno : 0;
    errno = saved;
    return ret;
}
int clock_getcpuclockid(pid_t pid, clockid_t *c) {
    clockid_t id = (clockid_t)((~(unsigned)pid << 3) | 2);
    struct timespec ts;
    int saved = errno;
    if (clock_getres(id, &ts)) { errno = saved; return ESRCH; }
    *c = id;
    return 0;
}
unsigned sleep(unsigned s) {
    struct timespec t = {s, 0}, rem = {0, 0};
    if (!nanosleep(&t, &rem)) return 0;
    return (unsigned)rem.tv_sec + (rem.tv_nsec >= 500000000 || !rem.tv_sec);
}
unsigned alarm(unsigned s) {
    struct itimerval v = {{0, 0}, {s, 0}}, old = {{0, 0}, {0, 0}};
    setitimer(ITIMER_REAL, &v, &old);
    return (unsigned)old.it_value.tv_sec + (old.it_value.tv_usec > 0);
}
int pause(void) { return (int)syscall(SYS_pause); }

/* kernel fd_set and sigset match the C library layout on x86-64 */
int select(int n, fd_set *restrict r, fd_set *restrict w, fd_set *restrict e, struct timeval *restrict t) {
    return (int)syscall(SYS_select, n, r, w, e, t);
}
int pselect(int n, fd_set *restrict r, fd_set *restrict w, fd_set *restrict e, const struct timespec *restrict t,
            const sigset_t *restrict mask) {
    struct timespec copy;
    if (t) copy = *t;
    struct { const sigset_t *m; size_t n; } arg = {mask, 8};
    return (int)syscall(SYS_pselect6, n, r, w, e, t ? &copy : NULL, &arg);
}
int posix_fadvise(int fd, off_t o, off_t n, int a) {
    int saved = errno, ret = syscall(SYS_fadvise64, fd, o, n, a) ? errno : 0;
    errno = saved;
    return ret;
}
int posix_fallocate(int fd, off_t o, off_t n) {
    int saved = errno, ret = syscall(SYS_fallocate, fd, 0, o, n) ? errno : 0;
    errno = saved;
    return ret;
}
int posix_madvise(void *a, size_t n, int advice) {
    if (advice < 0 || advice > 4) return EINVAL;
    if (advice == POSIX_MADV_DONTNEED) return 0;   /* Linux DONTNEED discards data */
    int saved = errno, ret = syscall(SYS_madvise, a, n, advice) ? errno : 0;
    errno = saved;
    return ret;
}

/* ---- exec family ---- */
int execv(const char *p, char *const a[]) { return execve(p, a, environ); }
static int execsearch(const char *file, char *const argv[], char *const envp[]) {
    if (!*file) { errno = ENOENT; return -1; }
    if (strchr(file, '/')) return execve(file, argv, envp);
    const char *path = getenv("PATH");
    if (!path) path = "/bin:/usr/bin";
    int denied = 0;
    char full[PATH_MAX];
    for (;;) {
        size_t n = strcspn(path, ":");
        if (n + strlen(file) + 2 <= sizeof full) {
            snprintf(full, sizeof full, "%.*s%s%s", (int)n, path, n ? "/" : "", file);
            execve(full, argv, envp);
            if (errno == ENOEXEC) {       /* run scripts without #! through the shell */
                int c = 0; while (argv[c]) c++;
                char *sh[c + 3];
                sh[0] = "sh"; sh[1] = full;
                for (int i = 1; i <= c; i++) sh[i + 1] = argv[i];
                if (!c) sh[2] = NULL;
                return execve("/bin/sh", sh, envp);
            }
            if (errno == EACCES) denied = 1;
            else if (errno != ENOENT && errno != ENOTDIR) return -1;
        }
        if (!path[n]) break;
        path += n + 1;
    }
    if (denied) errno = EACCES;
    return -1;
}
int execvp(const char *f, char *const a[]) { return execsearch(f, a, environ); }
#define COLLECT(want_env) \
    va_list ap; int n = 1; va_start(ap, arg0); \
    if (arg0) while (va_arg(ap, char *)) n++; else n = 0; \
    va_end(ap); \
    char *argv[n + 1]; va_start(ap, arg0); \
    argv[0] = (char *)arg0; \
    for (int i = 1; i <= n; i++) argv[i] = va_arg(ap, char *); \
    char **envp = environ; \
    if (want_env) envp = va_arg(ap, char **); \
    va_end(ap);
int execl(const char *p, const char *arg0, ...) { COLLECT(0) return execve(p, argv, envp); }
int execlp(const char *p, const char *arg0, ...) { COLLECT(0) return execsearch(p, argv, envp); }
int execle(const char *p, const char *arg0, ...) { COLLECT(1) return execve(p, argv, envp); }

/* ---- system ---- */
int system(const char *cmd) {
    if (!cmd) return !access("/bin/sh", X_OK);
    struct sigaction ign = {.sa_handler = SIG_IGN}, oi, oq;
    sigset_t chld, old;
    sigemptyset(&ign.sa_mask);
    sigemptyset(&chld); sigaddset(&chld, SIGCHLD);
    sigaction(SIGINT, &ign, &oi); sigaction(SIGQUIT, &ign, &oq);
    sigprocmask(SIG_BLOCK, &chld, &old);
    int status = -1;
    pid_t pid = fork();
    if (!pid) {
        sigaction(SIGINT, &oi, NULL); sigaction(SIGQUIT, &oq, NULL);
        sigprocmask(SIG_SETMASK, &old, NULL);
        execl("/bin/sh", "sh", "-c", "--", cmd, (char *)NULL);
        _exit(127);
    }
    if (pid > 0) while (waitpid(pid, &status, 0) < 0) if (errno != EINTR) { status = -1; break; }
    sigaction(SIGINT, &oi, NULL); sigaction(SIGQUIT, &oq, NULL);
    sigprocmask(SIG_SETMASK, &old, NULL);
    return status;
}

/* ---- posix_spawn ---- */
struct action { int op, fd, fd2, flags; mode_t mode; char *path; };
int posix_spawn_file_actions_init(posix_spawn_file_actions_t *a) { memset(a, 0, sizeof *a); return 0; }
int posix_spawn_file_actions_destroy(posix_spawn_file_actions_t *a) {
    struct action *v = (void *)a->__actions;
    for (int i = 0; i < a->__used; i++) free(v[i].path);
    free(v);
    memset(a, 0, sizeof *a);
    return 0;
}
static int addaction(posix_spawn_file_actions_t *a, struct action n) {
    if (n.fd < 0 || n.fd2 < 0) return EBADF;
    struct action *v = realloc(a->__actions, (size_t)(a->__used + 1) * sizeof *v);
    if (!v) return ENOMEM;
    v[a->__used++] = n;
    a->__actions = (void *)v;
    return 0;
}
int posix_spawn_file_actions_addclose(posix_spawn_file_actions_t *a, int fd) { return addaction(a, (struct action){.op = 0, .fd = fd}); }
int posix_spawn_file_actions_adddup2(posix_spawn_file_actions_t *a, int fd, int to) { return addaction(a, (struct action){.op = 1, .fd = fd, .fd2 = to}); }
int posix_spawn_file_actions_addopen(posix_spawn_file_actions_t *restrict a, int fd, const char *restrict path, int fl, mode_t m) {
    char *p = strdup(path);
    if (!p) return ENOMEM;
    int r = addaction(a, (struct action){.op = 2, .fd = fd, .flags = fl, .mode = m, .path = p});
    if (r) free(p);
    return r;
}
int posix_spawnattr_init(posix_spawnattr_t *a) { memset(a, 0, sizeof *a); return 0; }
int posix_spawnattr_destroy(posix_spawnattr_t *a) { (void)a; return 0; }
#define ATTR(name, field, T) \
    int posix_spawnattr_get##name(const posix_spawnattr_t *restrict a, T *restrict v) { *v = a->field; return 0; } \
    int posix_spawnattr_set##name(posix_spawnattr_t *a, T v) { a->field = v; return 0; }
ATTR(flags, __flags, short)
ATTR(pgroup, __pgrp, pid_t)
ATTR(schedpolicy, __policy, int)
#define ATTRP(name, field, T) \
    int posix_spawnattr_get##name(const posix_spawnattr_t *restrict a, T *restrict v) { *v = a->field; return 0; } \
    int posix_spawnattr_set##name(posix_spawnattr_t *restrict a, const T *restrict v) { a->field = *v; return 0; }
ATTRP(sigdefault, __sd, sigset_t)
ATTRP(sigmask, __ss, sigset_t)
ATTRP(schedparam, __sp, struct sched_param)

static int spawn(pid_t *pid, const char *path, const posix_spawn_file_actions_t *fa, const posix_spawnattr_t *at,
                 char *const argv[], char *const envp[], int search) {
    int pipefd[2], saved = errno;
    if (pipe(pipefd)) return errno;
    int report = fcntl(pipefd[1], F_DUPFD_CLOEXEC, 64L);
    close(pipefd[1]);
    fcntl(pipefd[0], F_SETFD, (long)FD_CLOEXEC);
    pid_t child = report < 0 ? -1 : fork();
    if (!child) {
        close(pipefd[0]);
        if (at) {
            short f = at->__flags;
            if (f & POSIX_SPAWN_SETSIGDEF) {
                struct sigaction d = {.sa_handler = SIG_DFL};
                for (int s = 1; s < NSIG; s++) if (sigismember(&at->__sd, s) == 1) sigaction(s, &d, NULL);
            }
            if ((f & POSIX_SPAWN_SETPGROUP) && setpgid(0, at->__pgrp)) goto fail;
            if ((f & POSIX_SPAWN_SETSCHEDULER) && sched_setscheduler(0, at->__policy, &at->__sp) < 0) goto fail;
            else if ((f & POSIX_SPAWN_SETSCHEDPARAM) && !(f & POSIX_SPAWN_SETSCHEDULER) && sched_setparam(0, &at->__sp)) goto fail;
            if (f & POSIX_SPAWN_RESETIDS) { if (setegid(getgid()) || seteuid(getuid())) goto fail; }
            if (f & POSIX_SPAWN_SETSIGMASK) sigprocmask(SIG_SETMASK, &at->__ss, NULL);
        }
        if (fa) {
            const struct action *v = (const void *)fa->__actions;
            for (int i = 0; i < fa->__used; i++) {
                if (v[i].op == 0) close(v[i].fd);
                else if (v[i].op == 1) {
                    if (v[i].fd == v[i].fd2) { if (fcntl(v[i].fd, F_SETFD, 0L)) goto fail; }
                    else if (dup2(v[i].fd, v[i].fd2) < 0) goto fail;
                } else {
                    int fd = open(v[i].path, v[i].flags, v[i].mode);
                    if (fd < 0) goto fail;
                    if (fd != v[i].fd) { if (dup2(fd, v[i].fd) < 0) goto fail; close(fd); }
                }
            }
        }
        if (search) execsearch(path, argv, envp); else execve(path, argv, envp);
    fail:;
        int e = errno;
        if (write(report, &e, sizeof e) != sizeof e) _exit(127);
        _exit(127);
    }
    int err = child < 0 ? errno : 0;
    if (report >= 0) close(report);
    if (child > 0) {
        int e;
        ssize_t n;
        do n = read(pipefd[0], &e, sizeof e); while (n < 0 && errno == EINTR);
        if (n == sizeof e) { err = e; while (waitpid(child, NULL, 0) < 0 && errno == EINTR) {} }
        else if (pid) *pid = child;
    }
    close(pipefd[0]);
    errno = saved;
    return err;
}
int posix_spawn(pid_t *restrict pid, const char *restrict path, const posix_spawn_file_actions_t *fa,
                const posix_spawnattr_t *restrict at, char *const argv[restrict], char *const envp[restrict]) {
    return spawn(pid, path, fa, at, argv, envp, 0);
}
int posix_spawnp(pid_t *restrict pid, const char *restrict file, const posix_spawn_file_actions_t *fa,
                 const posix_spawnattr_t *restrict at, char *const argv[restrict], char *const envp[restrict]) {
    return spawn(pid, file, fa, at, argv, envp, 1);
}

/* ---- paths, names, terminals ---- */
char *getcwd(char *buf, size_t n) {
    if (buf && !n) { errno = EINVAL; return NULL; }
    char tmp[PATH_MAX];
    long r = syscall(SYS_getcwd, tmp, sizeof tmp);
    if (r < 0) return NULL;
    if (!buf) return strdup(tmp);
    if ((size_t)r > n) { errno = ERANGE; return NULL; }
    return memcpy(buf, tmp, (size_t)r);
}
char *realpath(const char *restrict path, char *restrict out) {
    if (!path) { errno = EINVAL; return NULL; }
    if (!*path) { errno = ENOENT; return NULL; }
    char res[PATH_MAX], rest[2 * PATH_MAX], link[PATH_MAX];
    size_t len = 0;
    int links = 0;
    if (strlen(path) >= PATH_MAX) { errno = ENAMETOOLONG; return NULL; }
    strcpy(rest, path);
    if (*path != '/') { if (!getcwd(res, sizeof res)) return NULL; len = strlen(res); if (len == 1) len = 0; }
    char *p = rest;
    while (*p) {
        while (*p == '/') p++;
        size_t n = strcspn(p, "/");
        if (!n) break;
        if (n == 1 && *p == '.') { p += n; continue; }
        if (n == 2 && p[0] == '.' && p[1] == '.') {
            while (len && res[--len] != '/') {}
            p += n; continue;
        }
        if (len + n + 2 > PATH_MAX) { errno = ENAMETOOLONG; return NULL; }
        res[len] = '/'; memcpy(res + len + 1, p, n); res[len + 1 + n] = 0;
        p += n;
        ssize_t l = readlink(res, link, sizeof link - 1);
        if (l >= 0) {
            if (++links > 40) { errno = ELOOP; return NULL; }
            size_t tail = strlen(p);
            if ((size_t)l + tail >= sizeof rest) { errno = ENAMETOOLONG; return NULL; }
            memmove(rest + l, p, tail + 1);
            memcpy(rest, link, (size_t)l);
            p = rest;
            if (link[0] == '/') len = 0;
            continue;
        }
        if (errno != EINVAL) return NULL;
        len += 1 + n;
        if (*p == '/') {
            struct stat st;
            if (stat(res, &st)) return NULL;
            if (!S_ISDIR(st.st_mode)) { errno = ENOTDIR; return NULL; }
        }
    }
    if (!len) res[len++] = '/';
    res[len] = 0;
    return out ? strcpy(out, res) : strdup(res);
}

static int tempfill(char *tmpl, int dir) {
    static const char set[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    size_t n = strlen(tmpl);
    if (n < 6 || strcmp(tmpl + n - 6, "XXXXXX")) { errno = EINVAL; return -1; }
    for (int tries = 0; tries < 128; tries++) {
        unsigned char r[6];
        if (syscall(SYS_getrandom, r, sizeof r, 0) != sizeof r) return -1;
        for (int i = 0; i < 6; i++) tmpl[n - 6 + i] = set[r[i] % 62];
        int fd = dir ? mkdir(tmpl, 0700) : open(tmpl, O_RDWR | O_CREAT | O_EXCL, 0600);
        if (fd >= 0) return fd;
        if (errno != EEXIST) return -1;
    }
    return -1;
}
int mkstemp(char *t) { return tempfill(t, 0); }
char *mkdtemp(char *t) { return tempfill(t, 1) < 0 ? NULL : t; }

int uname(struct utsname *u) { return (int)syscall(SYS_uname, u); }
int gethostname(char *name, size_t n) {
    struct utsname u;
    if (uname(&u)) return -1;
    size_t len = strlen(u.nodename) + 1;
    memcpy(name, u.nodename, len < n ? len : n);
    return 0;
}
long gethostid(void) {
    unsigned id = 0;
    int fd = open("/etc/hostid", O_RDONLY);
    if (fd >= 0) { if (read(fd, &id, 4) != 4) id = 0; close(fd); }
    return (int)id;
}

int isatty(int fd) {
    struct winsize w;
    char k[64];
    if (syscall(SYS_ioctl, fd, TCGETS, k) == 0 || syscall(SYS_ioctl, fd, TIOCGWINSZ, &w) == 0) return 1;
    if (errno != EBADF) errno = ENOTTY;
    return 0;
}
int ttyname_r(int fd, char *buf, size_t n) {
    int saved = errno;
    if (!isatty(fd)) { int e = errno; errno = saved; return e; }
    char link[40], path[PATH_MAX];
    snprintf(link, sizeof link, "/proc/self/fd/%d", fd);
    ssize_t l = readlink(link, path, sizeof path - 1);
    if (l < 0) { int e = errno; errno = saved; return e; }
    errno = saved;
    if ((size_t)l >= n) return ERANGE;
    memcpy(buf, path, (size_t)l); buf[l] = 0;
    return 0;
}
char *ttyname(int fd) {
    static char buf[PATH_MAX];
    int e = ttyname_r(fd, buf, sizeof buf);
    if (e) { errno = e; return NULL; }
    return buf;
}
char *ctermid(char *s) { static char buf[L_ctermid]; return strcpy(s ? s : buf, "/dev/tty"); }
int posix_openpt(int flags) { return open("/dev/ptmx", flags); }
int grantpt(int fd) { unsigned n; return ioctl(fd, TIOCGPTN, &n); }     /* devpts sets ownership */
int unlockpt(int fd) { int zero = 0; return ioctl(fd, TIOCSPTLCK, &zero); }
char *ptsname(int fd) {
    static char buf[32];
    unsigned n;
    if (ioctl(fd, TIOCGPTN, &n)) return NULL;
    snprintf(buf, sizeof buf, "/dev/pts/%u", n);
    return buf;
}

/* termios: the kernel structure has 19 control characters, the C one 32 */
struct ktermios { unsigned iflag, oflag, cflag, lflag; unsigned char line, cc[19]; };
int tcgetattr(int fd, struct termios *t) {
    struct ktermios k;
    if (ioctl(fd, TCGETS, &k)) return -1;
    memset(t, 0, sizeof *t);
    t->c_iflag = k.iflag; t->c_oflag = k.oflag; t->c_cflag = k.cflag; t->c_lflag = k.lflag; t->c_line = k.line;
    memcpy(t->c_cc, k.cc, sizeof k.cc);
    return 0;
}
int tcsetattr(int fd, int act, const struct termios *t) {
    struct ktermios k = {t->c_iflag, t->c_oflag, t->c_cflag, t->c_lflag, t->c_line, {0}};
    memcpy(k.cc, t->c_cc, sizeof k.cc);
    unsigned long req = act == TCSANOW ? TCSETS : act == TCSADRAIN ? TCSETSW : act == TCSAFLUSH ? TCSETSF : 0;
    if (!req) { errno = EINVAL; return -1; }
    return ioctl(fd, req, &k);
}
speed_t cfgetospeed(const struct termios *t) { return t->c_cflag & CBAUD; }
speed_t cfgetispeed(const struct termios *t) { return t->c_cflag & CBAUD; }
int cfsetospeed(struct termios *t, speed_t s) {
    if (s & ~(speed_t)CBAUD) { errno = EINVAL; return -1; }
    t->c_cflag = (t->c_cflag & ~(tcflag_t)CBAUD) | s;
    return 0;
}
int cfsetispeed(struct termios *t, speed_t s) { return s ? cfsetospeed(t, s) : 0; }
int tcdrain(int fd) { return ioctl(fd, TCSBRK, (void *)1); }
int tcflush(int fd, int q) { return ioctl(fd, TCFLSH, (void *)(long)q); }
int tcflow(int fd, int a) { return ioctl(fd, TCXONC, (void *)(long)a); }
int tcsendbreak(int fd, int d) { (void)d; return ioctl(fd, TCSBRK, (void *)0); }
pid_t tcgetpgrp(int fd) { pid_t p; return ioctl(fd, TIOCGPGRP, &p) ? -1 : p; }
int tcsetpgrp(int fd, pid_t p) { return ioctl(fd, TIOCSPGRP, &p); }
pid_t tcgetsid(int fd) { pid_t p; return ioctl(fd, TIOCGSID, &p) ? -1 : p; }

/* ---- IPC helpers ---- */
key_t ftok(const char *path, int id) {
    struct stat st;
    if (stat(path, &st)) return -1;
    return (key_t)((st.st_ino & 0xffff) | (st.st_dev & 0xff) << 16 | (unsigned)(id & 0xff) << 24);
}
union semun { int val; void *buf; };
int semctl(int id, int num, int cmd, ...) {
    va_list ap; va_start(ap, cmd);
    union semun a = va_arg(ap, union semun);
    va_end(ap);
    return (int)syscall(SYS_semctl, id, num, cmd, a.buf);
}
mqd_t mq_open(const char *name, int flags, ...) {
    mode_t m = 0; struct mq_attr *attr = NULL;
    if (flags & O_CREAT) {
        va_list ap; va_start(ap, flags);
        m = va_arg(ap, mode_t); attr = va_arg(ap, struct mq_attr *);
        va_end(ap);
    }
    if (*name != '/') { errno = EINVAL; return -1; }
    return (mqd_t)syscall(SYS_mq_open, name + 1, flags, m, attr);
}
int mq_unlink(const char *name) {
    if (*name != '/') { errno = EINVAL; return -1; }
    return (int)syscall(SYS_mq_unlink, name + 1);
}
int mq_send(mqd_t q, const char *m, size_t n, unsigned p) { return mq_timedsend(q, m, n, p, NULL); }
ssize_t mq_receive(mqd_t q, char *m, size_t n, unsigned *p) { return mq_timedreceive(q, m, n, p, NULL); }
static int shmpath(const char *name, char *out, size_t n) {
    while (*name == '/') name++;
    if (!*name || strchr(name, '/')) { errno = EINVAL; return -1; }
    if ((size_t)snprintf(out, n, "/dev/shm/%s", name) >= n) { errno = ENAMETOOLONG; return -1; }
    return 0;
}
int shm_open(const char *name, int fl, mode_t m) {
    char p[NAME_MAX + 16];
    return shmpath(name, p, sizeof p) ? -1 : open(p, fl | O_NOFOLLOW | O_CLOEXEC, m);
}
int shm_unlink(const char *name) {
    char p[NAME_MAX + 16];
    return shmpath(name, p, sizeof p) ? -1 : unlink(p);
}

/* ---- byte order and addresses ---- */
#undef htonl
#undef htons
#undef ntohl
#undef ntohs
uint32_t htonl(uint32_t v) { return __builtin_bswap32(v); }
uint32_t ntohl(uint32_t v) { return __builtin_bswap32(v); }
uint16_t htons(uint16_t v) { return __builtin_bswap16(v); }
uint16_t ntohs(uint16_t v) { return __builtin_bswap16(v); }
