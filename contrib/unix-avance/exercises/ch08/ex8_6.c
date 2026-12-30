/* Ex. 8.6: make a zombie and look at it with ps */
#include "apue.h"
int main(void)
{
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork");
    if (pid == 0)
        _exit(0);
    siginfo_t si;
    waitid(P_PID, pid, &si, WEXITED | WNOWAIT);    /* dead, but not reaped */
    char cmd[64];
    snprintf(cmd, sizeof cmd, "ps -o pid=,stat=,comm= -p %ld", (long)pid);
    if (apue_system(cmd) < 0)
        err_sys("system");
    waitpid(pid, NULL, 0);
    return 0;
}
