/* Ex. 18.1: leave the terminal raw on exit; repair it with reset(1) */
#include "apue.h"
int main(void)
{
    if (tty_raw(STDIN_FILENO) < 0)
        err_sys("tty_raw");
    printf("terminal left in raw mode; type: reset<Control-J>\r\n");
    return 0;
}
