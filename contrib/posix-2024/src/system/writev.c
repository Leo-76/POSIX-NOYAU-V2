/* writev - POSIX.1-2024, <sys/...> */
#include "px_system.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/uio.h>

ssize_t px_writev(int fd, const struct iovec *iov, int count)
{
    return (ssize_t)syscall(SYS_writev, fd, iov, count);
}
