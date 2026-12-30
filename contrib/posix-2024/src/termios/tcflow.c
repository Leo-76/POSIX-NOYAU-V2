/* tcflow - POSIX.1-2024, <termios.h> */
#include "px_termios.h"
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>

int px_tcflow(int fd, int action)
{
    return ioctl(fd, TCXONC, action);
}
