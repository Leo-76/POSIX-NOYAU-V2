/* Descriptor table, shared open-file entries, pipes (ch. 7). */
#include <stddef.h>
#define FD_MAX 16
#define PIPE_SZ 64
struct pipe_ { unsigned char buf[PIPE_SZ]; size_t head, len; int readers, writers; };
struct file { int ref, writing; struct pipe_ *p; };
struct fdtab { struct file *f[FD_MAX]; };
int fd_pipe(struct fdtab *t, int fd[2]);
int fd_dup(struct fdtab *t, int fd);
int fd_close(struct fdtab *t, int fd);
/* >=0 bytes, -1 bad fd, -2 would block, -3 broken pipe */
long fd_read(struct fdtab *t, int fd, void *b, size_t n);
long fd_write(struct fdtab *t, int fd, const void *b, size_t n);
