/* accept - POSIX.1-2024, <sys/socket.h> */
#include "px_socket.h"
#include <sys/socket.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_accept(int fd, struct sockaddr *restrict addr, socklen_t *restrict len)
{
    return px_accept4(fd, addr, len, 0);
}
