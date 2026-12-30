/* Fig 10.23: wait with sigsuspend for a handler to set a flag */
#include "apue.h"
static volatile sig_atomic_t quitflag;
static void on_signal(int signo)
{
    ssize_t r;
    if (signo == SIGINT)
        r = write(1, "\ninterrupt\n", 11);
    else
        quitflag = 1;
    (void)r;
}
int main(void)
{
    sigset_t newmask, oldmask, zeromask;
    if (signal_restart(SIGINT, on_signal) == SIG_ERR || signal_restart(SIGQUIT, on_signal) == SIG_ERR)
        err_sys("signal error");
    sigemptyset(&zeromask);
    sigemptyset(&newmask);
    sigaddset(&newmask, SIGQUIT);
    if (sigprocmask(SIG_BLOCK, &newmask, &oldmask) < 0)
        err_sys("SIG_BLOCK error");
    while (quitflag == 0)
        sigsuspend(&zeromask);
    quitflag = 0;
    if (sigprocmask(SIG_SETMASK, &oldmask, NULL) < 0)
        err_sys("SIG_SETMASK error");
    return 0;
}
