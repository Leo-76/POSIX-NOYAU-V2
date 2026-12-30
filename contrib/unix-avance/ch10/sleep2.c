/* Fig 10.7-10.9: sleep built on alarm and longjmp, and what is wrong with it */
#include "apue.h"
#include <setjmp.h>
static jmp_buf env_alrm;
static void on_alarm(int signo) { longjmp(env_alrm, 1); }
static unsigned int sleep2(unsigned int seconds)
{
    if (signal(SIGALRM, on_alarm) == SIG_ERR)
        return seconds;
    if (setjmp(env_alrm) == 0) {
        alarm(seconds);
        pause();
    }
    return alarm(0);
}
/* a slow handler: the longjmp out of SIGALRM aborts it */
static void sig_int(int signo)
{
    volatile int k = 0;
    printf("\nsig_int starting\n");
    for (int i = 0; i < 300000; i++)
        for (int j = 0; j < 4000; j++)
            k += i * j;
    printf("sig_int finished\n");
}
int main(void)
{
    if (signal_restart(SIGINT, sig_int) == SIG_ERR)
        err_sys("signal(SIGINT) error");
    unsigned int unslept = sleep2(2);
    printf("sleep2 returned: %u\n", unslept);
    return 0;
}
