/* recv - POSIX.1-2024, <sys/socket.h> */
#include "px_socket.h"
#include <sys/socket.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

ssize_t px_recv(int fd, void *buf, size_t n, int flags)
{
    return px_recvfrom(fd, buf, n, flags, NULL, NULL);
}
