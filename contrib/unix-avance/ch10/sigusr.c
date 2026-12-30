/* Fig 10.2: one handler for SIGUSR1 and SIGUSR2 */
#include "apue.h"
static void sig_usr(int signo)
{
    const char *m = signo == SIGUSR1 ? "received SIGUSR1\n" : "received SIGUSR2\n";
    ssize_t r = write(STDOUT_FILENO, m, 17);
    (void)r;
}
int main(void)
{
    if (signal_restart(SIGUSR1, sig_usr) == SIG_ERR || signal_restart(SIGUSR2, sig_usr) == SIG_ERR)
        err_sys("can't catch SIGUSR");
    for (;;)
        pause();
}
