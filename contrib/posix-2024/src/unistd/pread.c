/* pread - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

ssize_t px_pread(int fd, void *buf, size_t n, off_t off)
{
    return (ssize_t)syscall(SYS_pread64, fd, buf, n, off);
}
