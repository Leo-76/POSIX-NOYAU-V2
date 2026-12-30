/* Fig 10.31: job control: save the terminal state around a stop */
#include "apue.h"
static void sig_tstp(int signo)
{
    sigset_t mask;
    /* a full screen program would restore the terminal here */
    sigemptyset(&mask);
    sigaddset(&mask, SIGTSTP);
    sigprocmask(SIG_UNBLOCK, &mask, NULL);
    signal(SIGTSTP, SIG_DFL);
    kill(getpid(), SIGTSTP);            /* stop here */
    signal_restart(SIGTSTP, sig_tstp);  /* continued: redraw */
}
int main(void)
{
    char buf[MAXLINE];
    ssize_t n;
    if (signal(SIGTSTP, SIG_IGN) == SIG_DFL)     /* only under job control */
        signal_restart(SIGTSTP, sig_tstp);
    while ((n = read(STDIN_FILENO, buf, sizeof buf)) > 0)
        if (writen(STDOUT_FILENO, buf, n) != n)
            err_sys("write error");
    if (n < 0)
        err_sys("read error");
    return 0;
}
