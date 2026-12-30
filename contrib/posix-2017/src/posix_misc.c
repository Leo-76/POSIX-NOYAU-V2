/* Signals, semaphores, spin locks, directories and tree walks. */
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <limits.h>
#include <linux/futex.h>
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

/* ---- signals ---- */
#define BIT(s) (1UL << (((s) - 1) % (8 * sizeof(long))))
#define WORD(s) (((s) - 1) / (8 * sizeof(long)))
static int badsig(int s) { if (s < 1 || s >= NSIG) { errno = EINVAL; return 1; } return 0; }
int sigemptyset(sigset_t *set) { memset(set, 0, sizeof *set); return 0; }
int sigfillset(sigset_t *set) {
    memset(set, 0, sizeof *set);
    unsigned long *w = (void *)set;
    w[0] = ~(BIT(32) | BIT(33));           /* reserved for the threading library */
    return 0;
}
int sigaddset(sigset_t *set, int s) { if (badsig(s)) return -1; ((unsigned long *)set)[WORD(s)] |= BIT(s); return 0; }
int sigdelset(sigset_t *set, int s) { if (badsig(s)) return -1; ((unsigned long *)set)[WORD(s)] &= ~BIT(s); return 0; }
int sigismember(const sigset_t *set, int s) { if (badsig(s)) return -1; return !!(((const unsigned long *)set)[WORD(s)] & BIT(s)); }

struct ksigaction { void (*handler)(int); unsigned long flags; void (*restorer)(void); unsigned long mask; };
__asm__(".text\n.local p17_restore\np17_restore:\n mov $15, %rax\n syscall\n");
extern void p17_restore(void) __attribute__((visibility("hidden")));
int sigaction(int s, const struct sigaction *restrict act, struct sigaction *restrict old) {
    struct ksigaction k, ko;
    if (s == 32 || s == 33) { errno = EINVAL; return -1; }
    if (act) {
        k.handler = act->sa_handler; k.flags = (unsigned long)act->sa_flags | 0x04000000 /* SA_RESTORER */;
        k.restorer = p17_restore; memcpy(&k.mask, &act->sa_mask, 8);
    }
    if (syscall(SYS_rt_sigaction, s, act ? &k : NULL, old ? &ko : NULL, 8)) return -1;
    if (old) {
        memset(old, 0, sizeof *old);
        old->sa_handler = ko.handler; old->sa_flags = (int)ko.flags; memcpy(&old->sa_mask, &ko.mask, 8);
    }
    return 0;
}
void (*signal(int s, void (*h)(int)))(int) {
    struct sigaction a, o;
    memset(&a, 0, sizeof a);
    a.sa_handler = h; a.sa_flags = SA_RESTART;
    return sigaction(s, &a, &o) ? SIG_ERR : o.sa_handler;
}
int sigprocmask(int how, const sigset_t *restrict set, sigset_t *restrict old) {
    if (old) memset(old, 0, sizeof *old);
    return (int)syscall(SYS_rt_sigprocmask, how, set, old, 8);
}
int pthread_sigmask(int how, const sigset_t *restrict set, sigset_t *restrict old) {
    int saved = errno, r = sigprocmask(how, set, old) ? errno : 0;
    errno = saved;
    return r;
}
int sigpending(sigset_t *set) { memset(set, 0, sizeof *set); return (int)syscall(SYS_rt_sigpending, set, 8); }
int sigsuspend(const sigset_t *set) { return (int)syscall(SYS_rt_sigsuspend, set, 8); }
int sigtimedwait(const sigset_t *restrict set, siginfo_t *restrict si, const struct timespec *restrict t) {
    return (int)syscall(SYS_rt_sigtimedwait, set, si, t, 8);
}
int sigwaitinfo(const sigset_t *restrict set, siginfo_t *restrict si) { return sigtimedwait(set, si, NULL); }
int sigwait(const sigset_t *restrict set, int *restrict sig) {
    int saved = errno, r;
    while ((r = sigtimedwait(set, NULL, NULL)) < 0 && errno == EINTR) {}
    int e = r < 0 ? errno : 0;
    errno = saved;
    if (!e) *sig = r;
    return e;
}
int sigaltstack(const stack_t *restrict s, stack_t *restrict o) { return (int)syscall(SYS_sigaltstack, s, o); }
int raise(int s) { return (int)syscall(SYS_tgkill, syscall(SYS_getpid), syscall(SYS_gettid), s); }
int killpg(pid_t g, int s) { if (g < 0) { errno = EINVAL; return -1; } return kill(-g, s); }
int sigqueue(pid_t pid, int s, const union sigval v) {
    siginfo_t si;
    memset(&si, 0, sizeof si);
    si.si_signo = s; si.si_code = SI_QUEUE; si.si_pid = getpid(); si.si_uid = getuid(); si.si_value = v;
    return (int)syscall(SYS_rt_sigqueueinfo, pid, s, &si);
}
static int changemask(int how, int s) {
    sigset_t set;
    sigemptyset(&set);
    return sigaddset(&set, s) ? -1 : sigprocmask(how, &set, NULL);
}
int sighold(int s) { return changemask(SIG_BLOCK, s); }
int sigrelse(int s) { return changemask(SIG_UNBLOCK, s); }
int sigignore(int s) { return signal(s, SIG_IGN) == SIG_ERR ? -1 : 0; }
int sigpause(int s) {
    sigset_t set;
    if (sigprocmask(SIG_BLOCK, NULL, &set) || sigdelset(&set, s)) return -1;
    return sigsuspend(&set);
}
void (*sigset(int s, void (*disp)(int)))(int) {
    struct sigaction a, o;
    sigset_t set, old;
    sigemptyset(&set);
    if (sigaddset(&set, s)) return SIG_ERR;
    if (disp == SIG_HOLD) {
        if (sigprocmask(SIG_BLOCK, &set, &old) || sigaction(s, NULL, &o)) return SIG_ERR;
    } else {
        memset(&a, 0, sizeof a);
        a.sa_handler = disp;
        if (sigaction(s, &a, &o) || sigprocmask(SIG_UNBLOCK, &set, &old)) return SIG_ERR;
    }
    return sigismember(&old, s) == 1 ? SIG_HOLD : o.sa_handler;
}
int siginterrupt(int s, int flag) {
    struct sigaction a;
    if (sigaction(s, NULL, &a)) return -1;
    if (flag) a.sa_flags &= ~SA_RESTART; else a.sa_flags |= SA_RESTART;
    return sigaction(s, &a, NULL);
}
void psignal(int s, const char *m) {
    int saved = errno;
    fprintf(stderr, "%s%s%s\n", m && *m ? m : "", m && *m ? ": " : "", strsignal(s));
    errno = saved;
}
void psiginfo(const siginfo_t *si, const char *m) { psignal(si->si_signo, m); }
void abort(void) {
    changemask(SIG_UNBLOCK, SIGABRT);
    raise(SIGABRT);
    signal(SIGABRT, SIG_DFL);             /* a handler returned: force termination */
    changemask(SIG_UNBLOCK, SIGABRT);
    raise(SIGABRT);
    _exit(127);
}

/* ---- semaphores (own layout on a futex: value, waiters, shared) ---- */
typedef struct { int value, waiters, shared; } Sem;
static long futex(int *a, int op, int shared, int val, const struct timespec *t) {
    if (!shared) op |= FUTEX_PRIVATE_FLAG;
    return syscall(SYS_futex, a, op, val, t, NULL, FUTEX_BITSET_MATCH_ANY);
}
int sem_init(sem_t *s, int pshared, unsigned v) {
    if (v > SEM_VALUE_MAX) { errno = EINVAL; return -1; }
    *(Sem *)s = (Sem){(int)v, 0, pshared};
    return 0;
}
int sem_destroy(sem_t *s) { (void)s; return 0; }
int sem_trywait(sem_t *sem) {
    Sem *s = (Sem *)sem;
    int v = __atomic_load_n(&s->value, __ATOMIC_RELAXED);
    while (v > 0)
        if (__atomic_compare_exchange_n(&s->value, &v, v - 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) return 0;
    errno = EAGAIN;
    return -1;
}
/* separate helper: the header declares sem_timedwait's time as non-null, sem_wait passes none */
static int semwait(sem_t *sem, const struct timespec *t) {
    Sem *s = (Sem *)sem;
    for (;;) {
        int saved = errno;
        if (!sem_trywait(sem)) return 0;
        errno = saved;
        if (t && (t->tv_nsec < 0 || t->tv_nsec >= 1000000000)) { errno = EINVAL; return -1; }
        __atomic_add_fetch(&s->waiters, 1, __ATOMIC_SEQ_CST);
        long r = futex(&s->value, FUTEX_WAIT_BITSET | FUTEX_CLOCK_REALTIME, s->shared, 0, t);
        __atomic_sub_fetch(&s->waiters, 1, __ATOMIC_SEQ_CST);
        if (r && errno != EAGAIN) return -1;
        errno = saved;
    }
}
int sem_wait(sem_t *s) { return semwait(s, NULL); }
int sem_timedwait(sem_t *restrict s, const struct timespec *restrict t) { return semwait(s, t); }
int sem_post(sem_t *sem) {
    Sem *s = (Sem *)sem;
    int v = __atomic_load_n(&s->value, __ATOMIC_RELAXED);
    do if (v == SEM_VALUE_MAX) { errno = EOVERFLOW; return -1; }
    while (!__atomic_compare_exchange_n(&s->value, &v, v + 1, 0, __ATOMIC_SEQ_CST, __ATOMIC_RELAXED));
    if (__atomic_load_n(&s->waiters, __ATOMIC_SEQ_CST)) futex(&s->value, FUTEX_WAKE, s->shared, 1, NULL);
    return 0;
}
int sem_getvalue(sem_t *restrict s, int *restrict v) { *v = __atomic_load_n(&((Sem *)s)->value, __ATOMIC_RELAXED); return 0; }
static int sempath(const char *name, char *out, size_t n) {
    while (*name == '/') name++;
    if (!*name || strchr(name, '/') || (size_t)snprintf(out, n, "/dev/shm/sem.p17-%s", name) >= n) { errno = EINVAL; return -1; }
    return 0;
}
sem_t *sem_open(const char *name, int flags, ...) {
    char path[NAME_MAX + 24];
    if (sempath(name, path, sizeof path)) return SEM_FAILED;
    mode_t mode = 0; unsigned value = 0;
    if (flags & O_CREAT) {
        va_list ap; va_start(ap, flags);
        mode = va_arg(ap, mode_t); value = va_arg(ap, unsigned);
        va_end(ap);
        if (value > SEM_VALUE_MAX) { errno = EINVAL; return SEM_FAILED; }
    }
    int fd = -1;
    if (flags & O_CREAT) {                 /* create fully initialised, then publish atomically */
        char tmp[] = "/dev/shm/p17tmp-XXXXXX";
        int t = mkstemp(tmp);
        if (t < 0) return SEM_FAILED;
        Sem init = {(int)value, 0, 1};
        if (fchmod(t, mode & 0777) || write(t, &init, sizeof init) != sizeof init || ftruncate(t, sizeof(sem_t))) {
            close(t); unlink(tmp); return SEM_FAILED;
        }
        if (!link(tmp, path)) fd = t;
        else { close(t); if (errno != EEXIST || (flags & O_EXCL)) { unlink(tmp); return SEM_FAILED; } }
        unlink(tmp);
    }
    if (fd < 0) fd = open(path, O_RDWR | O_NOFOLLOW);
    if (fd < 0) return SEM_FAILED;
    void *m = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    return m == MAP_FAILED ? SEM_FAILED : m;
}
int sem_close(sem_t *s) { return munmap(s, sizeof *s); }
int sem_unlink(const char *name) {
    char path[NAME_MAX + 24];
    return sempath(name, path, sizeof path) ? -1 : unlink(path);
}

/* ---- spin locks and once ---- */
int pthread_spin_init(pthread_spinlock_t *l, int pshared) { (void)pshared; __atomic_store_n(l, 0, __ATOMIC_RELEASE); return 0; }
int pthread_spin_destroy(pthread_spinlock_t *l) { (void)l; return 0; }
int pthread_spin_trylock(pthread_spinlock_t *l) { return __atomic_exchange_n(l, 1, __ATOMIC_ACQUIRE) ? EBUSY : 0; }
int pthread_spin_lock(pthread_spinlock_t *l) {
    while (pthread_spin_trylock(l)) while (__atomic_load_n(l, __ATOMIC_RELAXED)) __builtin_ia32_pause();
    return 0;
}
int pthread_spin_unlock(pthread_spinlock_t *l) { __atomic_store_n(l, 0, __ATOMIC_RELEASE); return 0; }
int pthread_once(pthread_once_t *ctl, void (*init)(void)) {
    int *c = (int *)ctl, expect = 0;      /* 0 new, 1 running, 2 done; cancellation in init unsupported */
    if (__atomic_load_n(c, __ATOMIC_ACQUIRE) == 2) return 0;
    if (__atomic_compare_exchange_n(c, &expect, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_ACQUIRE)) {
        init();
        __atomic_store_n(c, 2, __ATOMIC_RELEASE);
        futex(c, FUTEX_WAKE, 0, INT_MAX, NULL);
        return 0;
    }
    int saved = errno;
    while (__atomic_load_n(c, __ATOMIC_ACQUIRE) == 1) futex(c, FUTEX_WAIT, 0, 1, NULL);
    errno = saved;
    return 0;
}

/* ---- directories ---- */
struct p17dir { int fd; long tell; size_t pos, len; _Alignas(8) char buf[4096]; };
#define D(d) ((struct p17dir *)(d))
DIR *fdopendir(int fd) {
    struct stat st;
    if (fstat(fd, &st)) return NULL;
    if (!S_ISDIR(st.st_mode)) { errno = ENOTDIR; return NULL; }
    struct p17dir *d = calloc(1, sizeof *d);
    if (!d) return NULL;
    d->fd = fd;
    fcntl(fd, F_SETFD, (long)FD_CLOEXEC);
    return (DIR *)d;
}
DIR *opendir(const char *path) {
    int fd = open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd < 0) return NULL;
    DIR *d = fdopendir(fd);
    if (!d) close(fd);
    return d;
}
struct dirent *readdir(DIR *dir) {
    struct p17dir *d = D(dir);
    if (d->pos >= d->len) {
        long n = syscall(SYS_getdents64, d->fd, d->buf, sizeof d->buf);
        if (n <= 0) return NULL;
        d->len = (size_t)n; d->pos = 0;
    }
    struct dirent *e = (void *)(d->buf + d->pos);     /* kernel linux_dirent64 == struct dirent */
    d->pos += e->d_reclen;
    d->tell = e->d_off;
    return e;
}
int readdir_r(DIR *restrict d, struct dirent *restrict entry, struct dirent **restrict result) {
    int saved = errno;
    errno = 0;
    struct dirent *e = readdir(d);
    int err = errno;
    errno = saved;
    if (e) memcpy(entry, e, e->d_reclen < sizeof *entry ? e->d_reclen : sizeof *entry);
    *result = e ? entry : NULL;
    return err;
}
int closedir(DIR *d) { int fd = D(d)->fd; free(d); return close(fd); }
int dirfd(DIR *d) { return D(d)->fd; }
long telldir(DIR *d) { return D(d)->tell; }
void seekdir(DIR *d, long loc) { lseek(D(d)->fd, loc, SEEK_SET); D(d)->pos = D(d)->len = 0; D(d)->tell = loc; }
void rewinddir(DIR *d) { seekdir(d, 0); }
int alphasort(const struct dirent **a, const struct dirent **b) { return strcoll((*a)->d_name, (*b)->d_name); }
int scandir(const char *path, struct dirent ***out, int (*filter)(const struct dirent *),
            int (*cmp)(const struct dirent **, const struct dirent **)) {
    DIR *d = opendir(path);
    if (!d) return -1;
    struct dirent **v = NULL, *e;
    size_t n = 0, cap = 0;
    int saved = errno;
    while ((errno = 0, e = readdir(d))) {
        if (filter && !filter(e)) continue;
        if (n == cap) {
            struct dirent **w = realloc(v, (cap = cap * 2 + 16) * sizeof *v);
            if (!w) break;
            v = w;
        }
        if (!(v[n] = malloc(e->d_reclen))) break;
        memcpy(v[n++], e, e->d_reclen);
    }
    int err = errno;
    closedir(d);
    if (err) { while (n) free(v[--n]); free(v); errno = err; return -1; }
    if (cmp && n) qsort(v, n, sizeof *v, (int (*)(const void *, const void *))cmp);
    errno = saved;
    *out = v;
    return (int)n;
}

/* ---- ftw / nftw ---- */
struct walk {
    int (*nf)(const char *, const struct stat *, int, struct FTW *);
    int (*f)(const char *, const struct stat *, int);
    int flags; dev_t dev; char path[PATH_MAX];
};
struct chain { dev_t dev; ino_t ino; const struct chain *up; };
static int visit(struct walk *w, const struct stat *st, int type, int base, int level) {
    struct FTW info = {base, level};
    if (w->f) return w->f(w->path, st, type == FTW_SLN ? FTW_NS : type == FTW_DP ? FTW_D : type);
    return w->nf(w->path, st, type, &info);
}
static int walk(struct walk *w, int base, int level, const struct chain *up) {
    struct stat st = {0};
    int type;
    int phys = w->flags & FTW_PHYS;
    if (phys ? lstat(w->path, &st) : stat(w->path, &st)) {
        if (!phys && !lstat(w->path, &st) && S_ISLNK(st.st_mode)) type = FTW_SLN;
        else if (errno != EACCES && !level) return -1;
        else type = FTW_NS;
    } else if (S_ISDIR(st.st_mode)) type = FTW_D;
    else if (S_ISLNK(st.st_mode)) type = FTW_SL;
    else type = FTW_F;
    if (!level) w->dev = st.st_dev;
    else if ((w->flags & FTW_MOUNT) && type != FTW_NS && st.st_dev != w->dev) return 0;
    if (type != FTW_D) return visit(w, &st, type, base, level);
    for (const struct chain *c = up; c; c = c->up) if (c->dev == st.st_dev && c->ino == st.st_ino) return 0;
    DIR *d = opendir(w->path);
    if (!d) return errno == EACCES ? visit(w, &st, FTW_DNR, base, level) : -1;
    int r = 0;
    if (!(w->flags & FTW_DEPTH)) r = visit(w, &st, FTW_D, base, level);
    int cwd = -1;
    if (!r && (w->flags & FTW_CHDIR)) { cwd = open(".", O_RDONLY); if (cwd < 0 || fchdir(dirfd(d))) r = -1; }
    size_t len = strlen(w->path);
    struct chain me = {st.st_dev, st.st_ino, up};
    for (struct dirent *e; !r && (e = readdir(d));) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        size_t n = strlen(e->d_name), slash = len && w->path[len - 1] != '/';
        if (len + slash + n >= sizeof w->path) { errno = ENAMETOOLONG; r = -1; break; }
        if (slash) w->path[len] = '/';
        memcpy(w->path + len + slash, e->d_name, n + 1);
        r = walk(w, (int)(len + slash), level + 1, &me);
        w->path[len] = 0;
    }
    closedir(d);
    if (cwd >= 0) { if (fchdir(cwd) && !r) r = -1; close(cwd); }
    if (!r && (w->flags & FTW_DEPTH)) r = visit(w, &st, FTW_DP, base, level);
    return r;
}
static int start(struct walk *w, const char *path) {
    size_t n = strlen(path);
    if (!n) { errno = ENOENT; return -1; }
    if (n >= sizeof w->path) { errno = ENAMETOOLONG; return -1; }
    strcpy(w->path, path);
    while (n > 1 && w->path[n - 1] == '/') w->path[--n] = 0;
    const char *s = strrchr(w->path, '/');
    return walk(w, s && s[1] ? (int)(s - w->path + 1) : 0, 0, NULL);
}
int nftw(const char *path, int (*fn)(const char *, const struct stat *, int, struct FTW *), int depth, int flags) {
    (void)depth;
    struct walk w = {.nf = fn, .flags = flags};
    return start(&w, path);
}
int ftw(const char *path, int (*fn)(const char *, const struct stat *, int), int depth) {
    (void)depth;
    struct walk w = {.f = fn};
    return start(&w, path);
}
