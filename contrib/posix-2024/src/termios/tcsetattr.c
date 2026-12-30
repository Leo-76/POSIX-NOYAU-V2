/* tcsetattr - POSIX.1-2024, <termios.h> */
#include "px_termios.h"
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <string.h>
#include "kernel.h"

int px_tcsetattr(int fd, int actions, const struct termios *t)
{
    struct px_ktermios k;
    unsigned long request;

    switch (actions) {
    case TCSANOW:   request = TCSETS; break;
    case TCSADRAIN: request = TCSETSW; break;
    case TCSAFLUSH: request = TCSETSF; break;
    default:
        errno = EINVAL;
        return -1;
    }
    k.c_iflag = t->c_iflag;
    k.c_oflag = t->c_oflag;
    k.c_cflag = t->c_cflag;
    k.c_lflag = t->c_lflag;
    k.c_line = t->c_line;
    memcpy(k.c_cc, t->c_cc, sizeof k.c_cc);
    return ioctl(fd, request, &k);
}
