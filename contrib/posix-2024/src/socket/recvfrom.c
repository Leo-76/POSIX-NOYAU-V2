/* recvfrom - POSIX.1-2024, <sys/socket.h> */
#include "px_socket.h"
#include <sys/socket.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

ssize_t px_recvfrom(int fd, void *restrict buf, size_t n, int flags,
                    struct sockaddr *restrict addr, socklen_t *restrict len)
{
    return syscall(SYS_recvfrom, fd, buf, n, flags, addr, len);
}
