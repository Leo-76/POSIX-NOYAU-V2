/* cfsetispeed - POSIX.1-2024, <termios.h> */
#include "px_termios.h"
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>

/* An input speed of B0 means "same as output". */
int px_cfsetispeed(struct termios *t, speed_t speed)
{
    return speed == B0 ? 0 : px_cfsetospeed(t, speed);
}
