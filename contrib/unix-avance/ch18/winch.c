/* Fig 18.22: follow the terminal window size */
#include "apue.h"
static void pr_winsize(int fd)
{
    struct winsize w;
    if (ioctl(fd, TIOCGWINSZ, &w) < 0)
        err_sys("TIOCGWINSZ error");
    printf("%d rows, %d columns\n", w.ws_row, w.ws_col);
    fflush(stdout);
}
static void sig_winch(int signo)
{
    printf("SIGWINCH received\n");
    pr_winsize(STDIN_FILENO);
}
int main(void)
{
    if (!isatty(STDIN_FILENO))
        err_quit("not a terminal");
    if (signal_restart(SIGWINCH, sig_winch) == SIG_ERR)
        err_sys("signal error");
    pr_winsize(STDIN_FILENO);
    for (;;)
        pause();
}
