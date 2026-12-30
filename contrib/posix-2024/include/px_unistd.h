/* <unistd.h>; every function is prefixed with px_. */
#ifndef PX_UNISTD_H
#define PX_UNISTD_H

#include <unistd.h>
#include <sys/types.h>
#include <stddef.h>

_Noreturn void px__exit(int status);
int px_access(const char *path, int mode);
unsigned px_alarm(unsigned seconds);
int px_chdir(const char *path);
int px_chown(const char *path, uid_t owner, gid_t group);
int px_close(int fd);
int px_dup(int fd);
int px_dup2(int fd, int to);
int px_dup3(int fd, int to, int flags);
int px_execl(const char *path, const char *arg0, ...);
int px_execle(const char *path, const char *arg0, ...);
int px_execlp(const char *file, const char *arg0, ...);
int px_execv(const char *path, char *const argv[]);
int px_execve(const char *path, char *const argv[], char *const envp[]);
int px_execvp(const char *file, char *const argv[]);
int px_faccessat(int fd, const char *path, int mode, int flag);
int px_fchdir(int fd);
int px_fchown(int fd, uid_t owner, gid_t group);
int px_fchownat(int fd, const char *path, uid_t owner, gid_t group, int flag);
int px_fdatasync(int fd);
int px_fexecve(int fd, char *const argv[], char *const envp[]);
int px_fsync(int fd);
int px_ftruncate(int fd, off_t len);
char *px_getcwd(char *buf, size_t size);
gid_t px_getegid(void);
int px_getentropy(void *buf, size_t n);
uid_t px_geteuid(void);
gid_t px_getgid(void);
int px_getgroups(int n, gid_t list[]);
int px_gethostname(char *name, size_t size);
int px_getopt(int argc, char *const argv[], const char *options);
pid_t px_getpgid(pid_t pid);
pid_t px_getpgrp(void);
pid_t px_getpid(void);
pid_t px_getppid(void);
int px_getresgid(gid_t *r, gid_t *e, gid_t *s);
int px_getresuid(uid_t *r, uid_t *e, uid_t *s);
pid_t px_getsid(pid_t pid);
uid_t px_getuid(void);
int px_isatty(int fd);
int px_lchown(const char *path, uid_t owner, gid_t group);
int px_link(const char *p1, const char *p2);
int px_linkat(int fd1, const char *p1, int fd2, const char *p2, int flag);
int px_lockf(int fd, int function, off_t size);
off_t px_lseek(int fd, off_t off, int whence);
int px_nice(int incr);
int px_pause(void);
int px_pipe(int fd[2]);
int px_pipe2(int fd[2], int flags);
int px_posix_close(int fd, int flag);
ssize_t px_pread(int fd, void *buf, size_t n, off_t off);
ssize_t px_pwrite(int fd, const void *buf, size_t n, off_t off);
ssize_t px_read(int fd, void *buf, size_t n);
ssize_t px_readlink(const char *restrict path, char *restrict buf, size_t n);
ssize_t px_readlinkat(int fd, const char *restrict path, char *restrict buf, size_t n);
int px_rmdir(const char *path);
int px_setpgid(pid_t pid, pid_t group);
pid_t px_setsid(void);
unsigned px_sleep(unsigned seconds);
void px_swab(const void *restrict src, void *restrict dst, ssize_t n);
int px_symlink(const char *target, const char *path);
int px_symlinkat(const char *target, int fd, const char *path);
void px_sync(void);
pid_t px_tcgetpgrp(int fd);
int px_tcsetpgrp(int fd, pid_t group);
int px_truncate(const char *path, off_t len);
char *px_ttyname(int fd);
int px_ttyname_r(int fd, char *buf, size_t size);
int px_unlink(const char *path);
int px_unlinkat(int fd, const char *path, int flag);
ssize_t px_write(int fd, const void *buf, size_t n);

#endif
