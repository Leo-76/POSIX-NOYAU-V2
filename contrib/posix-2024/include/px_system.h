/* <sys/...>; every function is prefixed with px_. */
#ifndef PX_SYSTEM_H
#define PX_SYSTEM_H

#include <signal.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <sys/statvfs.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/utsname.h>

int px_fstatvfs(int fd, struct statvfs *restrict out);
int px_getpriority(int which, id_t who);
int px_getrlimit(int resource, struct rlimit *limit);
int px_getrusage(int who, struct rusage *usage);
int px_pselect(int n, fd_set *restrict r, fd_set *restrict w, fd_set *restrict e, const struct timespec *restrict timeout, const sigset_t *restrict mask);
ssize_t px_readv(int fd, const struct iovec *iov, int count);
int px_select(int n, fd_set *restrict r, fd_set *restrict w, fd_set *restrict e, struct timeval *restrict timeout);
int px_setpriority(int which, id_t who, int value);
int px_setrlimit(int resource, const struct rlimit *limit);
int px_statvfs(const char *restrict path, struct statvfs *restrict out);
clock_t px_times(struct tms *buf);
int px_uname(struct utsname *name);
int px_utimes(const char *path, const struct timeval times[2]);
ssize_t px_writev(int fd, const struct iovec *iov, int count);

/* Descriptor sets (macros in <sys/select.h>). */
#define px_FD_ZERO(set) do { \
    for (int px_i_ = 0; px_i_ < FD_SETSIZE / __NFDBITS; px_i_++) __FDS_BITS(set)[px_i_] = 0; \
} while (0)
#define px_FD_SET(fd, set) ((void)(__FDS_BITS(set)[(fd) / __NFDBITS] |= (__fd_mask)(1UL << ((fd) % __NFDBITS))))
#define px_FD_CLR(fd, set) ((void)(__FDS_BITS(set)[(fd) / __NFDBITS] &= (__fd_mask)~(1UL << ((fd) % __NFDBITS))))
#define px_FD_ISSET(fd, set) ((__FDS_BITS(set)[(fd) / __NFDBITS] & (__fd_mask)(1UL << ((fd) % __NFDBITS))) != 0)

#endif
