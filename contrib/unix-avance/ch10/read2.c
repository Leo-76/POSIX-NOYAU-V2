/* Fig 10.11: read with a timeout through longjmp */
#include "apue.h"
#include <setjmp.h>
static jmp_buf env_alrm;
static void on_alarm(int signo) { longjmp(env_alrm, 1); }
int main(void)
{
    char line[MAXLINE];
    if (signal_restart(SIGALRM, on_alarm) == SIG_ERR)
        err_sys("signal error");
    if (setjmp(env_alrm) != 0)
        err_quit("read timeout");
    alarm(10);
    ssize_t n = read(STDIN_FILENO, line, MAXLINE);
    if (n < 0)
        err_sys("read error");
    alarm(0);
    writen(STDOUT_FILENO, line, n);
    return 0;
}
