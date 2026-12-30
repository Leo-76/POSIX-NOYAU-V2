/* Fig 18.11: read and set the character size */
#include "apue.h"
int main(void)
{
    struct termios t;
    if (tcgetattr(STDIN_FILENO, &t) < 0)
        err_sys("tcgetattr error");
    switch (t.c_cflag & CSIZE) {
    case CS5: puts("5 bits/byte"); break;
    case CS6: puts("6 bits/byte"); break;
    case CS7: puts("7 bits/byte"); break;
    case CS8: puts("8 bits/byte"); break;
    default:  puts("unknown bits/byte");
    }
    t.c_cflag = (t.c_cflag & ~CSIZE) | CS8;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &t) < 0)
        err_sys("tcsetattr error");
    return 0;
}
