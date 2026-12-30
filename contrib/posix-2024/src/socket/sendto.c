/* sendto - POSIX.1-2024, <sys/socket.h> */
#include "px_socket.h"
#include <sys/socket.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

ssize_t px_sendto(int fd, const void *buf, size_t n, int flags,
                  const struct sockaddr *addr, socklen_t len)
{
    return syscall(SYS_sendto, fd, buf, n, flags, addr, len);
}
