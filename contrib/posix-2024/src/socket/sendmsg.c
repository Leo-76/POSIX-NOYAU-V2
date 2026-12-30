/* sendmsg - POSIX.1-2024, <sys/socket.h> */
#include "px_socket.h"
#include <sys/socket.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>

ssize_t px_sendmsg(int fd, const struct msghdr *msg, int flags)
{
    return syscall(SYS_sendmsg, fd, msg, flags);
}
