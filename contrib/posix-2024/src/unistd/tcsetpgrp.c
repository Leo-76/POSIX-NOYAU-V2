/* tcsetpgrp - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/ioctl.h>

int px_tcsetpgrp(int fd, pid_t group)
{
    int g = group;

    return ioctl(fd, TIOCSPGRP, &g);
}
