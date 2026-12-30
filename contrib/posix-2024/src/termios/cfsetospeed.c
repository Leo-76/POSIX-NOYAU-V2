/* cfsetospeed - POSIX.1-2024, <termios.h> */
#include "px_termios.h"
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>

/* Linux keeps one speed for both directions in c_cflag. */
int px_cfsetospeed(struct termios *t, speed_t speed)
{
    if ((speed & ~(speed_t)CBAUD) != 0) {
        errno = EINVAL;
        return -1;
    }
    t->c_cflag = (t->c_cflag & ~(tcflag_t)CBAUD) | speed;
    t->c_ispeed = t->c_ospeed = speed;
    return 0;
}
