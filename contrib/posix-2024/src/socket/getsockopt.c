/* getsockopt - POSIX.1-2024, <sys/socket.h> */
#include "px_socket.h"
#include <sys/socket.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_getsockopt(int fd, int level, int name, void *restrict value, socklen_t *restrict len)
{
    return (int)syscall(SYS_getsockopt, fd, level, name, value, len);
}
