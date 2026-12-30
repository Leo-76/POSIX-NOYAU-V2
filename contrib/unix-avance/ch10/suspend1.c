/* Fig 10.22: protect a region, then wait with sigsuspend */
#include "apue.h"
static void sig_int(int signo) { pr_mask("\nin sig_int:"); }
int main(void)
{
    sigset_t newmask, oldmask, waitmask;
    pr_mask("program start:");
    if (signal_restart(SIGINT, sig_int) == SIG_ERR)
        err_sys("signal error");
    sigemptyset(&waitmask);
    sigaddset(&waitmask, SIGUSR1);
    sigemptyset(&newmask);
    sigaddset(&newmask, SIGINT);
    if (sigprocmask(SIG_BLOCK, &newmask, &oldmask) < 0)
        err_sys("SIG_BLOCK error");
    pr_mask("in critical region:");
    fflush(stdout);
    if (sigsuspend(&waitmask) != -1)
        err_sys("sigsuspend error");
    pr_mask("after return from sigsuspend:");
    if (sigprocmask(SIG_SETMASK, &oldmask, NULL) < 0)
        err_sys("SIG_SETMASK error");
    pr_mask("program exit:");
    return 0;
}
