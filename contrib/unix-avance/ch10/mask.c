/* Fig 10.20: signal masks, sigsetjmp and siglongjmp */
#include "apue.h"
#include <setjmp.h>
static sigjmp_buf jmpbuf;
static volatile sig_atomic_t canjump;
static void sig_usr1(int signo)
{
    if (!canjump)
        return;
    pr_mask("starting sig_usr1:");
    alarm(3);
    for (time_t start = time(NULL); time(NULL) <= start + 5; )
        ;
    pr_mask("finishing sig_usr1:");
    canjump = 0;
    siglongjmp(jmpbuf, 1);
}
static void on_alarm(int signo) { pr_mask("in sig_alrm:"); }
int main(void)
{
    signal_restart(SIGUSR1, sig_usr1);
    signal_restart(SIGALRM, on_alarm);
    pr_mask("starting main:");
    if (sigsetjmp(jmpbuf, 1)) {
        pr_mask("ending main:");
        exit(0);
    }
    canjump = 1;
    for (;;)
        pause();
}
