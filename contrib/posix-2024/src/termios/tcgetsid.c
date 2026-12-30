/* tcgetsid - POSIX.1-2024, <termios.h> */
#include "px_termios.h"
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>

pid_t px_tcgetsid(int fd)
{
    int sid;

    return ioctl(fd, TIOCGSID, &sid) == 0 ? sid : -1;
}
