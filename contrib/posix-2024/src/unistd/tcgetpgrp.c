/* tcgetpgrp - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/ioctl.h>

pid_t px_tcgetpgrp(int fd)
{
    int group;

    return ioctl(fd, TIOCGPGRP, &group) == 0 ? group : -1;
}
