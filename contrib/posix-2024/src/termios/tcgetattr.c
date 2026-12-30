/* tcgetattr - POSIX.1-2024, <termios.h> */
#include "px_termios.h"
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <string.h>
#include "kernel.h"

int px_tcgetattr(int fd, struct termios *t)
{
    struct px_ktermios k;

    if (ioctl(fd, TCGETS, &k) != 0)
        return -1;
    memset(t, 0, sizeof *t);
    t->c_iflag = k.c_iflag;
    t->c_oflag = k.c_oflag;
    t->c_cflag = k.c_cflag;
    t->c_lflag = k.c_lflag;
    t->c_line = k.c_line;
    memcpy(t->c_cc, k.c_cc, sizeof k.c_cc);
    t->c_ispeed = t->c_ospeed = k.c_cflag & CBAUD;
    return 0;
}
