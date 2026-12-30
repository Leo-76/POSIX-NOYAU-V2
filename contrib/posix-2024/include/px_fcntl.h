/* <fcntl.h>; every function is prefixed with px_. */
#ifndef PX_FCNTL_H
#define PX_FCNTL_H

#include <fcntl.h>
#include <sys/types.h>

int px_creat(const char *path, mode_t mode);
int px_fcntl(int fd, int cmd, ...);
int px_open(const char *path, int flags, ...);
int px_openat(int fd, const char *path, int flags, ...);
int px_posix_fadvise(int fd, off_t offset, off_t len, int advice);
int px_posix_fallocate(int fd, off_t offset, off_t len);

#endif
