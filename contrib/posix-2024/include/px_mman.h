/* <sys/mman.h>; every function is prefixed with px_. */
#ifndef PX_MMAN_H
#define PX_MMAN_H

#include <sys/mman.h>
#include <sys/types.h>

int px_mlock(const void *addr, size_t len);
int px_mlockall(int flags);
void *px_mmap(void *addr, size_t len, int prot, int flags, int fd, off_t off);
int px_mprotect(void *addr, size_t len, int prot);
int px_msync(void *addr, size_t len, int flags);
int px_munlock(const void *addr, size_t len);
int px_munlockall(void);
int px_munmap(void *addr, size_t len);
int px_posix_madvise(void *addr, size_t len, int advice);
int px_shm_open(const char *name, int flags, mode_t mode);
int px_shm_unlink(const char *name);

#endif
