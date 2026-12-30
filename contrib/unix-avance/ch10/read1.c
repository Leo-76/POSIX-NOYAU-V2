/* Fig 10.10: read with a timeout through alarm (has a race) */
#include "apue.h"
static void on_alarm(int signo) { }
int main(void)
{
    char line[MAXLINE];
    if (signal_intr(SIGALRM, on_alarm) == SIG_ERR)
        err_sys("signal error");
    alarm(10);
    ssize_t n = read(STDIN_FILENO, line, MAXLINE);
    int e = errno;
    alarm(0);
    if (n < 0) {
        errno = e;
        err_sys("read error");
    }
    writen(STDOUT_FILENO, line, n);
    return 0;
}
