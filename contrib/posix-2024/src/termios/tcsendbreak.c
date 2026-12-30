/* tcsendbreak - POSIX.1-2024, <termios.h> */
#include "px_termios.h"
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>

int px_tcsendbreak(int fd, int duration)
{
    (void)duration;     /* implementation-defined: a standard-length break */
    return ioctl(fd, TCSBRK, 0);
}
