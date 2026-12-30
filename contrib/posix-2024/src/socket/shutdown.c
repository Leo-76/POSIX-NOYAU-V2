/* shutdown - POSIX.1-2024, <sys/socket.h> */
#include "px_socket.h"
#include <sys/socket.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_shutdown(int fd, int how)
{
    return (int)syscall(SYS_shutdown, fd, how);
}
