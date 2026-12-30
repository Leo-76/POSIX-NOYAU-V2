/* <sys/stat.h>; every function is prefixed with px_. */
#ifndef PX_STAT_H
#define PX_STAT_H

#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>

int px_chmod(const char *path, mode_t mode);
int px_fchmod(int fd, mode_t mode);
int px_fchmodat(int fd, const char *path, mode_t mode, int flag);
int px_fstat(int fd, struct stat *st);
int px_fstatat(int fd, const char *restrict path, struct stat *restrict st, int flag);
int px_futimens(int fd, const struct timespec times[2]);
int px_lstat(const char *restrict path, struct stat *restrict st);
int px_mkdir(const char *path, mode_t mode);
int px_mkdirat(int fd, const char *path, mode_t mode);
int px_mkfifo(const char *path, mode_t mode);
int px_mkfifoat(int fd, const char *path, mode_t mode);
int px_mknod(const char *path, mode_t mode, dev_t dev);
int px_mknodat(int fd, const char *path, mode_t mode, dev_t dev);
int px_stat(const char *restrict path, struct stat *restrict st);
mode_t px_umask(mode_t mask);
int px_utimensat(int fd, const char *path, const struct timespec times[2], int flag);

#endif
