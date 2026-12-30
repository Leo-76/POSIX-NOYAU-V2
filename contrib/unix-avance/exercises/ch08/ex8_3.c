/* Ex. 8.3: Figure 8.6 with waitid and siginfo */
#include "apue.h"
static void run(int how)
{
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork");
    if (pid == 0) {
        volatile int zero = 0;
        if (how == 0) exit(7);
        if (how == 1) abort();
        exit(1 / zero);
    }
    siginfo_t si;
    if (waitid(P_PID, pid, &si, WEXITED) < 0)
        err_sys("waitid");
    if (si.si_code == CLD_EXITED)
        printf("normal termination, exit status = %d\n", si.si_status);
    else
        printf("abnormal termination, signal number = %d%s\n", si.si_status,
               si.si_code == CLD_DUMPED ? " (core file generated)" : "");
    fflush(stdout);
}
int main(void)
{
    for (int i = 0; i < 3; i++)
        run(i);
    return 0;
}
