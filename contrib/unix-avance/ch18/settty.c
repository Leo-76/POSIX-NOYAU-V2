/* Fig 18.10: disable the interrupt character, change end of file to ^B */
#include "apue.h"
int main(void)
{
    struct termios t;
    if (!isatty(STDIN_FILENO))
        err_quit("standard input is not a terminal device");
    long vdisable = fpathconf(STDIN_FILENO, _PC_VDISABLE);
    if (vdisable < 0)
        err_quit("fpathconf error or _POSIX_VDISABLE not in effect");
    if (tcgetattr(STDIN_FILENO, &t) < 0)
        err_sys("tcgetattr error");
    t.c_cc[VINTR] = (cc_t)vdisable;
    t.c_cc[VEOF] = 2;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) < 0)
        err_sys("tcsetattr error");
    return 0;
}
