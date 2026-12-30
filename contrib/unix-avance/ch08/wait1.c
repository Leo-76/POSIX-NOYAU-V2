/* Fig 8.6: the different exit statuses */
#include "apue.h"
static void run(int how)
{
    int status;
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    if (pid == 0) {
        volatile int zero = 0;
        if (how == 0) exit(7);
        if (how == 1) abort();
        status = 1 / zero;          /* SIGFPE */
        exit(status);
    }
    if (wait(&status) != pid)
        err_sys("wait error");
    pr_exit(status);
    fflush(stdout);
}
int main(void)
{
    for (int i = 0; i < 3; i++)
        run(i);
    return 0;
}
