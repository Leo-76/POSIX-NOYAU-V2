/* Fig 1.7 and 1.10: a minimal shell that survives SIGINT */
#include "apue.h"
static void sig_int(int signo)
{
    ssize_t r = write(STDOUT_FILENO, "interrupt\n% ", 12);
    (void)r;
}
int main(void)
{
    char buf[MAXLINE];
    int status;
    if (signal_restart(SIGINT, sig_int) == SIG_ERR)
        err_sys("signal error");
    printf("%% ");
    fflush(stdout);
    while (fgets(buf, MAXLINE, stdin) != NULL) {
        buf[strcspn(buf, "\n")] = 0;
        pid_t pid = fork();
        if (pid < 0)
            err_sys("fork error");
        if (pid == 0) {
            execlp(buf, buf, (char *)0);
            err_ret("couldn't execute: %s", buf);
            _exit(127);
        }
        if (waitpid(pid, &status, 0) < 0)
            err_sys("waitpid error");
        printf("%% ");
        fflush(stdout);
    }
    return 0;
}
