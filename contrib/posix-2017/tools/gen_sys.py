#!/usr/bin/env python3
"""Generate src/syscalls.c: POSIX interfaces that map directly onto one Linux system call.
Note: the set*id family acts on the calling thread only (no multi-thread broadcast), and these
wrappers are not thread cancellation points."""
import pathlib
# "return|name|params|syscall|arguments"
T = r"""
ssize_t|read|int fd, void *b, size_t n|read|fd, b, n
ssize_t|write|int fd, const void *b, size_t n|write|fd, b, n
ssize_t|pread|int fd, void *b, size_t n, off_t o|pread64|fd, b, n, o
ssize_t|pwrite|int fd, const void *b, size_t n, off_t o|pwrite64|fd, b, n, o
ssize_t|readv|int fd, const struct iovec *v, int n|readv|fd, v, n
ssize_t|writev|int fd, const struct iovec *v, int n|writev|fd, v, n
int|close|int fd|close|fd
off_t|lseek|int fd, off_t o, int w|lseek|fd, o, w
int|dup|int fd|dup|fd
int|dup2|int a, int b|dup2|a, b
int|pipe|int p[2]|pipe|p
int|poll|struct pollfd *p, nfds_t n, int t|poll|p, n, t
int|chdir|const char *p|chdir|p
int|fchdir|int fd|fchdir|fd
int|mkdir|const char *p, mode_t m|mkdir|p, m
int|mkdirat|int d, const char *p, mode_t m|mkdirat|d, p, m
int|rmdir|const char *p|rmdir|p
int|unlink|const char *p|unlink|p
int|unlinkat|int d, const char *p, int f|unlinkat|d, p, f
int|link|const char *a, const char *b|link|a, b
int|linkat|int a, const char *p, int b, const char *q, int f|linkat|a, p, b, q, f
int|symlink|const char *a, const char *b|symlink|a, b
int|symlinkat|const char *a, int d, const char *b|symlinkat|a, d, b
ssize_t|readlink|const char *restrict p, char *restrict b, size_t n|readlink|p, b, n
ssize_t|readlinkat|int d, const char *restrict p, char *restrict b, size_t n|readlinkat|d, p, b, n
int|rename|const char *a, const char *b|rename|a, b
int|renameat|int a, const char *p, int b, const char *q|renameat|a, p, b, q
int|chmod|const char *p, mode_t m|chmod|p, m
int|fchmod|int fd, mode_t m|fchmod|fd, m
int|chown|const char *p, uid_t u, gid_t g|chown|p, u, g
int|fchown|int fd, uid_t u, gid_t g|fchown|fd, u, g
int|lchown|const char *p, uid_t u, gid_t g|lchown|p, u, g
int|fchownat|int d, const char *p, uid_t u, gid_t g, int f|fchownat|d, p, u, g, f
int|access|const char *p, int m|access|p, m
int|faccessat|int d, const char *p, int m, int f|faccessat2|d, p, m, f
mode_t|umask|mode_t m|umask|m
int|stat|const char *restrict p, struct stat *restrict s|stat|p, s
int|fstat|int fd, struct stat *s|fstat|fd, s
int|lstat|const char *restrict p, struct stat *restrict s|lstat|p, s
int|fstatat|int d, const char *restrict p, struct stat *restrict s, int f|newfstatat|d, p, s, f
int|mknod|const char *p, mode_t m, dev_t dv|mknod|p, m, dv
int|mknodat|int d, const char *p, mode_t m, dev_t dv|mknodat|d, p, m, dv
int|truncate|const char *p, off_t n|truncate|p, n
int|ftruncate|int fd, off_t n|ftruncate|fd, n
int|fsync|int fd|fsync|fd
int|fdatasync|int fd|fdatasync|fd
void|sync|void|sync|
int|utimensat|int d, const char *p, const struct timespec t[2], int f|utimensat|d, p, t, f
int|futimens|int fd, const struct timespec t[2]|utimensat|fd, NULL, t, 0
pid_t|getpid|void|getpid|
pid_t|getppid|void|getppid|
uid_t|getuid|void|getuid|
uid_t|geteuid|void|geteuid|
gid_t|getgid|void|getgid|
gid_t|getegid|void|getegid|
int|getgroups|int n, gid_t *l|getgroups|n, l
int|setuid|uid_t u|setuid|u
int|setgid|gid_t g|setgid|g
int|seteuid|uid_t u|setresuid|-1, u, -1
int|setegid|gid_t g|setresgid|-1, g, -1
int|setreuid|uid_t r, uid_t e|setreuid|r, e
int|setregid|gid_t r, gid_t e|setregid|r, e
pid_t|getpgid|pid_t p|getpgid|p
pid_t|getpgrp|void|getpgrp|
pid_t|getsid|pid_t p|getsid|p
int|setpgid|pid_t p, pid_t g|setpgid|p, g
pid_t|setpgrp|void|setpgid|0, 0
pid_t|setsid|void|setsid|
pid_t|fork|void|fork|
int|execve|const char *p, char *const a[], char *const e[]|execve|p, a, e
int|fexecve|int fd, char *const a[], char *const e[]|execveat|fd, "", a, e, 0x1000
pid_t|waitpid|pid_t p, int *s, int o|wait4|p, s, o, NULL
int|kill|pid_t p, int s|kill|p, s
int|getrlimit|int r, struct rlimit *l|getrlimit|r, l
int|setrlimit|int r, const struct rlimit *l|setrlimit|r, l
int|getrusage|int w, struct rusage *u|getrusage|w, u
int|setpriority|int w, id_t who, int v|setpriority|w, who, v
int|getitimer|int w, struct itimerval *v|getitimer|w, v
int|setitimer|int w, const struct itimerval *restrict v, struct itimerval *restrict o|setitimer|w, v, o
clock_t|times|struct tms *t|times|t
int|clock_getres|clockid_t c, struct timespec *t|clock_getres|c, t
int|clock_gettime|clockid_t c, struct timespec *t|clock_gettime|c, t
int|clock_settime|clockid_t c, const struct timespec *t|clock_settime|c, t
int|nanosleep|const struct timespec *r, struct timespec *m|nanosleep|r, m
int|sched_yield|void|sched_yield|
int|sched_get_priority_max|int p|sched_get_priority_max|p
int|sched_get_priority_min|int p|sched_get_priority_min|p
int|sched_getparam|pid_t p, struct sched_param *s|sched_getparam|p, s
int|sched_setparam|pid_t p, const struct sched_param *s|sched_setparam|p, s
int|sched_getscheduler|pid_t p|sched_getscheduler|p
int|sched_setscheduler|pid_t p, int pol, const struct sched_param *s|sched_setscheduler|p, pol, s
int|sched_rr_get_interval|pid_t p, struct timespec *t|sched_rr_get_interval|p, t
void *|mmap|void *a, size_t n, int pr, int fl, int fd, off_t o|mmap|a, n, pr, fl, fd, o
int|munmap|void *a, size_t n|munmap|a, n
int|mprotect|void *a, size_t n, int p|mprotect|a, n, p
int|msync|void *a, size_t n, int f|msync|a, n, f
int|mlock|const void *a, size_t n|mlock|a, n
int|munlock|const void *a, size_t n|munlock|a, n
int|mlockall|int f|mlockall|f
int|munlockall|void|munlockall|
int|socket|int d, int t, int p|socket|d, t, p
int|socketpair|int d, int t, int p, int v[2]|socketpair|d, t, p, v
int|bind|int fd, const struct sockaddr *a, socklen_t n|bind|fd, a, n
int|listen|int fd, int n|listen|fd, n
int|accept|int fd, struct sockaddr *restrict a, socklen_t *restrict n|accept|fd, a, n
int|connect|int fd, const struct sockaddr *a, socklen_t n|connect|fd, a, n
ssize_t|send|int fd, const void *b, size_t n, int f|sendto|fd, b, n, f, NULL, 0
ssize_t|sendto|int fd, const void *b, size_t n, int f, const struct sockaddr *a, socklen_t l|sendto|fd, b, n, f, a, l
ssize_t|sendmsg|int fd, const struct msghdr *m, int f|sendmsg|fd, m, f
ssize_t|recv|int fd, void *b, size_t n, int f|recvfrom|fd, b, n, f, NULL, NULL
ssize_t|recvfrom|int fd, void *restrict b, size_t n, int f, struct sockaddr *restrict a, socklen_t *restrict l|recvfrom|fd, b, n, f, a, l
ssize_t|recvmsg|int fd, struct msghdr *m, int f|recvmsg|fd, m, f
int|getsockname|int fd, struct sockaddr *restrict a, socklen_t *restrict n|getsockname|fd, a, n
int|getpeername|int fd, struct sockaddr *restrict a, socklen_t *restrict n|getpeername|fd, a, n
int|getsockopt|int fd, int l, int o, void *restrict v, socklen_t *restrict n|getsockopt|fd, l, o, v, n
int|setsockopt|int fd, int l, int o, const void *v, socklen_t n|setsockopt|fd, l, o, v, n
int|shutdown|int fd, int h|shutdown|fd, h
int|shmget|key_t k, size_t n, int f|shmget|k, n, f
void *|shmat|int id, const void *a, int f|shmat|id, a, f
int|shmdt|const void *a|shmdt|a
int|shmctl|int id, int c, struct shmid_ds *b|shmctl|id, c, b
int|semget|key_t k, int n, int f|semget|k, n, f
int|semop|int id, struct sembuf *o, size_t n|semop|id, o, n
int|msgget|key_t k, int f|msgget|k, f
int|msgsnd|int id, const void *p, size_t n, int f|msgsnd|id, p, n, f
ssize_t|msgrcv|int id, void *p, size_t n, long t, int f|msgrcv|id, p, n, t, f
int|msgctl|int id, int c, struct msqid_ds *b|msgctl|id, c, b
int|mq_timedsend|mqd_t q, const char *m, size_t n, unsigned p, const struct timespec *t|mq_timedsend|q, m, n, p, t
ssize_t|mq_timedreceive|mqd_t q, char *restrict m, size_t n, unsigned *restrict p, const struct timespec *restrict t|mq_timedreceive|q, m, n, p, t
int|mq_notify|mqd_t q, const struct sigevent *e|mq_notify|q, e
int|mq_close|mqd_t q|close|q
int|mq_getattr|mqd_t q, struct mq_attr *a|mq_getsetattr|q, NULL, a
int|mq_setattr|mqd_t q, const struct mq_attr *restrict n, struct mq_attr *restrict o|mq_getsetattr|q, n, o
"""
HDR = """errno fcntl poll sched signal stddef stdio stdlib sys/ipc sys/mman sys/msg sys/resource sys/sem sys/shm
sys/socket sys/stat sys/syscall sys/time sys/times sys/types sys/uio sys/wait time unistd mqueue""".split()
out = ['/* Generated by tools/gen_sys.py */'] + [f"#include <{h}.h>" for h in HDR]
names = []
for line in T.strip().splitlines():
    ret, name, params, sc, args = line.split("|")
    call = f"syscall(SYS_{sc}{', ' if args else ''}{args})"
    body = f"{call};" if ret == "void" else f"return ({ret}){call};"
    out.append(f"{ret} {name}({params}) {{ {body} }}")
(pathlib.Path(__file__).resolve().parent.parent / "src/syscalls.c").write_text("\n".join(out) + "\n")
