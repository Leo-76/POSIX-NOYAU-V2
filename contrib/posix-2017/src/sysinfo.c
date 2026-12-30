/* sysconf, pathconf, confstr, statvfs, login names, the utmpx database, lockf, sockatmark. */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pwd.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/statfs.h>
#include <sys/statvfs.h>
#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <linux/sockios.h>
#include <unistd.h>
#include <utmpx.h>

static long from_limit(int which) {
    struct rlimit r;
    if (getrlimit(which, &r)) return -1;
    return r.rlim_cur == RLIM_INFINITY ? -1 : (long)r.rlim_cur;
}
static long processors(int configured) {
    if (!configured) {
        unsigned long mask[64] = {0};
        int n = 0;
        if (syscall(SYS_sched_getaffinity, 0, sizeof mask, mask) > 0) for (int i = 0; i < 64; i++) n += __builtin_popcountl(mask[i]);
        return n ? n : 1;
    }
    FILE *f = fopen("/sys/devices/system/cpu/possible", "re");
    int a = 0, b = 0, n = f ? fscanf(f, "%d-%d", &a, &b) : 0;
    if (f) fclose(f);
    return n == 2 ? b - a + 1 : 1;
}
static long memory_pages(int available) {
    struct sysinfo s;
    if (sysinfo(&s)) return -1;
    return (long)((unsigned long long)(available ? s.freeram : s.totalram) * s.mem_unit / 4096);
}
static long read_number(const char *path, long fallback) {
    FILE *f = fopen(path, "re");
    long v = fallback;
    if (f && fscanf(f, "%ld", &v) != 1) v = fallback;
    if (f) fclose(f);
    return v;
}
long sysconf(int name) {
    switch (name) {
#define V(sc, value) case sc: return (value);
    V(_SC_ARG_MAX, from_limit(RLIMIT_STACK) < 0 || from_limit(RLIMIT_STACK) / 4 > 6291456 ? 6291456 : from_limit(RLIMIT_STACK) / 4 < 131072 ? 131072 : from_limit(RLIMIT_STACK) / 4)
    V(_SC_CHILD_MAX, from_limit(RLIMIT_NPROC)) V(_SC_OPEN_MAX, from_limit(RLIMIT_NOFILE)) V(_SC_CLK_TCK, 100)
    V(_SC_NGROUPS_MAX, read_number("/proc/sys/kernel/ngroups_max", 65536)) V(_SC_PAGESIZE, 4096) V(_SC_PHYS_PAGES, memory_pages(0)) V(_SC_AVPHYS_PAGES, memory_pages(1))
    V(_SC_NPROCESSORS_CONF, processors(1)) V(_SC_NPROCESSORS_ONLN, processors(0))
    V(_SC_STREAM_MAX, 16) V(_SC_TZNAME_MAX, -1) V(_SC_VERSION, 200809L) V(_SC_2_VERSION, 200809L) V(_SC_XOPEN_VERSION, 700)
    V(_SC_JOB_CONTROL, 1) V(_SC_SAVED_IDS, 1) V(_SC_REGEXP, 1) V(_SC_SHELL, 1) V(_SC_SPAWN, 200809L) V(_SC_SPIN_LOCKS, 200809L)
    V(_SC_REALTIME_SIGNALS, 200809L) V(_SC_PRIORITY_SCHEDULING, 200809L) V(_SC_TIMERS, 200809L) V(_SC_ASYNCHRONOUS_IO, 200809L)
    V(_SC_PRIORITIZED_IO, 200809L) V(_SC_SYNCHRONIZED_IO, 200809L) V(_SC_FSYNC, 200809L) V(_SC_MAPPED_FILES, 200809L) V(_SC_MEMLOCK, 200809L)
    V(_SC_MEMLOCK_RANGE, 200809L) V(_SC_MEMORY_PROTECTION, 200809L) V(_SC_MESSAGE_PASSING, 200809L) V(_SC_SEMAPHORES, 200809L)
    V(_SC_SHARED_MEMORY_OBJECTS, 200809L) V(_SC_THREADS, 200809L) V(_SC_THREAD_SAFE_FUNCTIONS, 200809L) V(_SC_BARRIERS, 200809L)
    V(_SC_CLOCK_SELECTION, 200809L) V(_SC_CPUTIME, 200809L) V(_SC_MONOTONIC_CLOCK, 200809L) V(_SC_READER_WRITER_LOCKS, 200809L)
    V(_SC_THREAD_CPUTIME, 200809L) V(_SC_TIMEOUTS, 200809L) V(_SC_ADVISORY_INFO, 200809L) V(_SC_IPV6, 200809L) V(_SC_RAW_SOCKETS, 200809L)
    V(_SC_2_C_BIND, 200809L) V(_SC_2_C_DEV, 200809L) V(_SC_2_CHAR_TERM, 200809L) V(_SC_2_SW_DEV, 200809L) V(_SC_2_LOCALEDEF, 200809L)
    V(_SC_THREAD_ATTR_STACKADDR, 200809L) V(_SC_THREAD_ATTR_STACKSIZE, 200809L) V(_SC_THREAD_PRIORITY_SCHEDULING, 200809L)
    V(_SC_THREAD_PRIO_INHERIT, 200809L) V(_SC_THREAD_PRIO_PROTECT, 200809L) V(_SC_THREAD_PROCESS_SHARED, 200809L)
    V(_SC_THREAD_ROBUST_PRIO_INHERIT, -1) V(_SC_THREAD_ROBUST_PRIO_PROTECT, -1)
    V(_SC_AIO_LISTIO_MAX, -1) V(_SC_AIO_MAX, -1) V(_SC_AIO_PRIO_DELTA_MAX, 20) V(_SC_DELAYTIMER_MAX, 2147483647) V(_SC_MQ_OPEN_MAX, -1)
    V(_SC_MQ_PRIO_MAX, 32768) V(_SC_RTSIG_MAX, 32) V(_SC_SEM_NSEMS_MAX, -1) V(_SC_SEM_VALUE_MAX, 2147483647) V(_SC_SIGQUEUE_MAX, from_limit(RLIMIT_SIGPENDING))
    V(_SC_TIMER_MAX, -1) V(_SC_BC_BASE_MAX, 99) V(_SC_BC_DIM_MAX, 2048) V(_SC_BC_SCALE_MAX, 99) V(_SC_BC_STRING_MAX, 1000)
    V(_SC_COLL_WEIGHTS_MAX, 255) V(_SC_EXPR_NEST_MAX, 32) V(_SC_LINE_MAX, 2048) V(_SC_RE_DUP_MAX, 0x7fff) V(_SC_CHARCLASS_NAME_MAX, 2048)
    V(_SC_IOV_MAX, 1024) V(_SC_ATEXIT_MAX, 2147483647) V(_SC_GETGR_R_SIZE_MAX, 1024) V(_SC_GETPW_R_SIZE_MAX, 1024) V(_SC_LOGIN_NAME_MAX, 256)
    V(_SC_TTY_NAME_MAX, 32) V(_SC_THREAD_DESTRUCTOR_ITERATIONS, 4) V(_SC_THREAD_KEYS_MAX, 1024) V(_SC_THREAD_STACK_MIN, 16384) V(_SC_THREAD_THREADS_MAX, -1)
    V(_SC_HOST_NAME_MAX, 64) V(_SC_SYMLOOP_MAX, -1) V(_SC_SS_REPL_MAX, -1) V(_SC_XOPEN_CRYPT, 1) V(_SC_XOPEN_ENH_I18N, 1) V(_SC_XOPEN_UNIX, 1)
    V(_SC_XOPEN_SHM, 1) V(_SC_XOPEN_REALTIME, 1) V(_SC_XOPEN_REALTIME_THREADS, 1) V(_SC_XOPEN_STREAMS, -1) V(_SC_XOPEN_LEGACY, 1)
    V(_SC_2_FORT_DEV, -1) V(_SC_2_FORT_RUN, -1) V(_SC_2_UPE, -1) V(_SC_SPORADIC_SERVER, -1) V(_SC_THREAD_SPORADIC_SERVER, -1)
    V(_SC_TYPED_MEMORY_OBJECTS, -1) V(_SC_TRACE, -1) V(_SC_TRACE_EVENT_FILTER, -1) V(_SC_TRACE_INHERIT, -1) V(_SC_TRACE_LOG, -1)
    V(_SC_2_PBS, -1) V(_SC_2_PBS_ACCOUNTING, -1) V(_SC_2_PBS_CHECKPOINT, -1) V(_SC_2_PBS_LOCATE, -1) V(_SC_2_PBS_MESSAGE, -1) V(_SC_2_PBS_TRACK, -1)
#undef V
    default: errno = EINVAL; return -1;
    }
}
static long path_value(const struct statfs *s, int name, int have) {
    switch (name) {
    case _PC_LINK_MAX:
        if (have && (unsigned long)s->f_type == 0xef53) return 65000;       /* ext2/3/4 */
        if (have && (unsigned long)s->f_type == 0x9123683e) return 65535;   /* btrfs */
        return 127;
    case _PC_MAX_CANON: case _PC_MAX_INPUT: return 255;
    case _PC_NAME_MAX: return have ? (long)s->f_namelen : -1;
    case _PC_PATH_MAX: return 4096;
    case _PC_PIPE_BUF: return 4096;
    case _PC_CHOWN_RESTRICTED: return 1;
    case _PC_NO_TRUNC: return 1;
    case _PC_VDISABLE: return 0;
    case _PC_SYNC_IO: case _PC_ASYNC_IO: case _PC_PRIO_IO: return -1;
    case _PC_FILESIZEBITS: return 64;
    case _PC_SYMLINK_MAX: return -1;
    case _PC_2_SYMLINKS: return 1;
    case _PC_REC_INCR_XFER_SIZE: case _PC_REC_MAX_XFER_SIZE: case _PC_REC_MIN_XFER_SIZE: case _PC_REC_XFER_ALIGN:
    case _PC_ALLOC_SIZE_MIN: return have ? (long)s->f_bsize : 4096;
    case _PC_SOCK_MAXBUF: return -1;
    default: errno = EINVAL; return -1;
    }
}
long pathconf(const char *path, int name) {
    struct statfs s;
    if (statfs(path, &s)) return -1;
    return path_value(&s, name, 1);
}
long fpathconf(int fd, int name) {
    struct statfs s;
    if (fcntl(fd, F_GETFD) < 0) return -1;
    return path_value(&s, name, !fstatfs(fd, &s));
}
size_t confstr(int name, char *buf, size_t len) {
    const char *v;
    switch (name) {
    case _CS_PATH: v = "/bin:/usr/bin"; break;
    case _CS_POSIX_V7_WIDTH_RESTRICTED_ENVS: v = "POSIX_V7_LP64_OFF64"; break;
    case _CS_V7_ENV: v = "POSIXLY_CORRECT=1"; break;
    case _CS_POSIX_V7_LP64_OFF64_CFLAGS: case _CS_POSIX_V7_LP64_OFF64_LDFLAGS: v = "-m64"; break;
    case _CS_POSIX_V7_LP64_OFF64_LIBS: case _CS_POSIX_V7_ILP32_OFF32_LIBS: case _CS_POSIX_V7_ILP32_OFFBIG_LIBS: v = ""; break;
    case _CS_GNU_LIBC_VERSION: v = ""; break;
    default: errno = EINVAL; return 0;
    }
    size_t n = strlen(v) + 1;
    if (buf && len) { size_t c = n < len ? n : len; memcpy(buf, v, c - 1); buf[c - 1] = 0; }
    return n;
}
static void to_statvfs(const struct statfs *s, struct statvfs *v) {
    memset(v, 0, sizeof *v);
    v->f_bsize = (unsigned long)s->f_bsize; v->f_frsize = (unsigned long)(s->f_frsize ? s->f_frsize : s->f_bsize);
    v->f_blocks = s->f_blocks; v->f_bfree = s->f_bfree; v->f_bavail = s->f_bavail;
    v->f_files = s->f_files; v->f_ffree = s->f_ffree; v->f_favail = s->f_ffree;
    memcpy(&v->f_fsid, &s->f_fsid, sizeof v->f_fsid);
    v->f_flag = (unsigned long)s->f_flags & ~0x20UL;          /* drop the kernel's "flags are valid" bit */
    v->f_namemax = (unsigned long)s->f_namelen;
}
int statvfs(const char *restrict path, struct statvfs *restrict v) {
    struct statfs s;
    if (statfs(path, &s)) return -1;
    to_statvfs(&s, v);
    return 0;
}
int fstatvfs(int fd, struct statvfs *v) {
    struct statfs s;
    if (fstatfs(fd, &s)) return -1;
    to_statvfs(&s, v);
    return 0;
}

int getlogin_r(char *buf, size_t size) {
    uid_t uid = (uid_t)read_number("/proc/self/loginuid", -1);
    if (uid == (uid_t)-1) return ENXIO;
    struct passwd pw, *p;
    char store[4096];
    int rc = getpwuid_r(uid, &pw, store, sizeof store, &p);
    if (rc) return rc;
    if (!p) return ENXIO;
    if (strlen(pw.pw_name) >= size) return ERANGE;
    strcpy(buf, pw.pw_name);
    return 0;
}
char *getlogin(void) {
    static char name[256];
    int rc = getlogin_r(name, sizeof name);
    if (rc) { errno = rc; return NULL; }
    return name;
}

/* ---- utmpx ---- */
static int ut_fd = -1;
static struct utmpx ut_entry;
static int ut_open(void) {
    if (ut_fd < 0) ut_fd = open("/var/run/utmp", O_RDWR | O_CLOEXEC);
    if (ut_fd < 0) ut_fd = open("/var/run/utmp", O_RDONLY | O_CLOEXEC);
    return ut_fd;
}
void setutxent(void) { if (ut_open() >= 0) lseek(ut_fd, 0, SEEK_SET); }
void endutxent(void) { if (ut_fd >= 0) close(ut_fd); ut_fd = -1; }
struct utmpx *getutxent(void) {
    if (ut_open() < 0 || read(ut_fd, &ut_entry, sizeof ut_entry) != sizeof ut_entry) return NULL;
    return &ut_entry;
}
static int ut_is_process(short t) { return t == INIT_PROCESS || t == LOGIN_PROCESS || t == USER_PROCESS || t == DEAD_PROCESS; }
static int ut_matches(const struct utmpx *e, const struct utmpx *id) {
    if (ut_is_process(id->ut_type)) return ut_is_process(e->ut_type) && !strncmp(e->ut_id, id->ut_id, sizeof e->ut_id);
    return e->ut_type == id->ut_type;
}
struct utmpx *getutxid(const struct utmpx *id) {
    struct utmpx *e;
    while ((e = getutxent())) if (ut_matches(e, id)) return e;
    errno = ESRCH;
    return NULL;
}
struct utmpx *getutxline(const struct utmpx *line) {
    struct utmpx *e;
    while ((e = getutxent())) if ((e->ut_type == LOGIN_PROCESS || e->ut_type == USER_PROCESS) && !strncmp(e->ut_line, line->ut_line, sizeof e->ut_line)) return e;
    errno = ESRCH;
    return NULL;
}
struct utmpx *pututxline(const struct utmpx *u) {
    struct utmpx copy = *u;                            /* u may point at ut_entry */
    if (ut_open() < 0) return NULL;
    struct flock lock = {.l_type = F_WRLCK, .l_whence = SEEK_SET};
    if (fcntl(ut_fd, F_SETLKW, &lock)) return NULL;
    lseek(ut_fd, 0, SEEK_SET);
    off_t at = -1;
    struct utmpx e;
    for (off_t o = 0; read(ut_fd, &e, sizeof e) == sizeof e; o += sizeof e) if (ut_matches(&e, &copy)) { at = o; break; }
    if (at < 0) { at = lseek(ut_fd, 0, SEEK_END); at -= at % (off_t)sizeof e; }
    int ok = pwrite(ut_fd, &copy, sizeof copy, at) == sizeof copy;
    int err = errno;
    lock.l_type = F_UNLCK;
    fcntl(ut_fd, F_SETLK, &lock);
    errno = err;
    if (!ok) return NULL;
    lseek(ut_fd, at + (off_t)sizeof copy, SEEK_SET);
    ut_entry = copy;
    return &ut_entry;
}

int lockf(int fd, int op, off_t len) {
    struct flock l = {.l_type = F_WRLCK, .l_whence = SEEK_CUR, .l_start = 0, .l_len = len};
    switch (op) {
    case F_ULOCK: l.l_type = F_UNLCK; return fcntl(fd, F_SETLK, &l);
    case F_LOCK: return fcntl(fd, F_SETLKW, &l);
    case F_TLOCK: return fcntl(fd, F_SETLK, &l);
    case F_TEST:
        if (fcntl(fd, F_GETLK, &l)) return -1;
        if (l.l_type == F_UNLCK || l.l_pid == getpid()) return 0;
        errno = EACCES;
        return -1;
    default: errno = EINVAL; return -1;
    }
}
int sockatmark(int fd) {
    int mark;
    return ioctl(fd, SIOCATMARK, &mark) < 0 ? -1 : mark;
}
