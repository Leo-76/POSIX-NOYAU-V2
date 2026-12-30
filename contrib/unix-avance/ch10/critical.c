/* Fig 10.15: block SIGQUIT around a critical region */
#include "apue.h"
static void sig_quit(int signo)
{
    ssize_t r = write(1, "caught SIGQUIT\n", 15);
    (void)r;
    signal(SIGQUIT, SIG_DFL);
}
int main(void)
{
    sigset_t newmask, oldmask, pending;
    if (signal_restart(SIGQUIT, sig_quit) == SIG_ERR)
        err_sys("can't catch SIGQUIT");
    sigemptyset(&newmask);
    sigaddset(&newmask, SIGQUIT);
    if (sigprocmask(SIG_BLOCK, &newmask, &oldmask) < 0)
        err_sys("SIG_BLOCK error");
    sleep(5);
    if (sigpending(&pending) < 0)
        err_sys("sigpending error");
    if (sigismember(&pending, SIGQUIT))
        printf("\nSIGQUIT pending\n");
    fflush(stdout);
    if (sigprocmask(SIG_SETMASK, &oldmask, NULL) < 0)
        err_sys("SIG_SETMASK error");
    printf("SIGQUIT unblocked\n");
    fflush(stdout);
    sleep(5);
    return 0;
}
