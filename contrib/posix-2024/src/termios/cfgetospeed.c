/* cfgetospeed - POSIX.1-2024, <termios.h> */
#include "px_termios.h"
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>

speed_t px_cfgetospeed(const struct termios *t)
{
    return t->c_cflag & CBAUD;
}
