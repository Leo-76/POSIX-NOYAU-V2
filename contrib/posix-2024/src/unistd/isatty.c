/* isatty - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/ioctl.h>
#include <termios.h>

int px_isatty(int fd)
{
    struct termios t;

    return ioctl(fd, TCGETS, &t) == 0;
}
