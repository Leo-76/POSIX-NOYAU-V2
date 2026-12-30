/* sockatmark - POSIX.1-2024, <sys/socket.h> */
#include "px_socket.h"
#include <sys/socket.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/ioctl.h>

int px_sockatmark(int fd)
{
    int mark;

    return ioctl(fd, SIOCATMARK, &mark) == 0 ? mark : -1;
}
