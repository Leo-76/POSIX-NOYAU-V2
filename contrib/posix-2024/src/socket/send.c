/* send - POSIX.1-2024, <sys/socket.h> */
#include "px_socket.h"
#include <sys/socket.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

ssize_t px_send(int fd, const void *buf, size_t n, int flags)
{
    return px_sendto(fd, buf, n, flags, NULL, 0);
}
