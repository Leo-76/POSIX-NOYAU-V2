/* posix_getdents - POSIX.1-2024, <dirent.h> */
#include "px_dirent.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>

/* The kernel's linux_dirent64 records match struct dirent on 64-bit Linux. */
ssize_t px_posix_getdents(int fd, void *buf, size_t n, int flags)
{
    if (flags != 0) {
        errno = EINVAL;
        return -1;
    }
    return syscall(SYS_getdents64, fd, buf, n);
}
