/* socketpair - POSIX.1-2024, <sys/socket.h> */
#include "px_socket.h"
#include <sys/socket.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_socketpair(int domain, int type, int protocol, int fd[2])
{
    return (int)syscall(SYS_socketpair, domain, type, protocol, fd);
}
