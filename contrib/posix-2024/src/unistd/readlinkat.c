/* readlinkat - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/syscall.h>
#include <unistd.h>

ssize_t px_readlinkat(int fd, const char *restrict path, char *restrict buf, size_t n)
{
    return (ssize_t)syscall(SYS_readlinkat, fd, path, buf, n);
}
