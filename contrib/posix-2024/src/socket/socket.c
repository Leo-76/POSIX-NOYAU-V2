/* socket - POSIX.1-2024, <sys/socket.h> */
#include "px_socket.h"
#include <sys/socket.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_socket(int domain, int type, int protocol)
{
    return (int)syscall(SYS_socket, domain, type, protocol);
}
