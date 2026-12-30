/* tcflush - POSIX.1-2024, <termios.h> */
#include "px_termios.h"
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>

int px_tcflush(int fd, int queue)
{
    return ioctl(fd, TCFLSH, queue);
}
