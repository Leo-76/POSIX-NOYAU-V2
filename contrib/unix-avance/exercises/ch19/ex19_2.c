/* Ex. 19.2: the settings of a freshly opened pseudo terminal */
#include "apue.h"
int main(void)
{
    char name[64];
    struct termios t;
    struct winsize w;
    int m = ptym_open(name, sizeof name), s = m < 0 ? -1 : ptys_open(name);
    if (s < 0 || tcgetattr(s, &t) < 0 || ioctl(s, TIOCGWINSZ, &w) < 0)
        err_sys("pty");
    printf("iflag %#o oflag %#o cflag %#o lflag %#o\n", t.c_iflag, t.c_oflag, t.c_cflag, t.c_lflag);
    printf("echo %d canonical %d signals %d VINTR %d VEOF %d speed code %#o\n", !!(t.c_lflag & ECHO),
           !!(t.c_lflag & ICANON), !!(t.c_lflag & ISIG), t.c_cc[VINTR], t.c_cc[VEOF],
           (unsigned)cfgetospeed(&t));
    printf("window %u rows, %u columns\n", w.ws_row, w.ws_col);
    return 0;
}
