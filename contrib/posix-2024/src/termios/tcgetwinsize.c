/* tcgetwinsize - POSIX.1-2024, <termios.h> */
#include "px_termios.h"
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>

int px_tcgetwinsize(int fd, struct winsize *size)
{
    return ioctl(fd, TIOCGWINSZ, size);
}
