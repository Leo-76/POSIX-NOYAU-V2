/* Fig 9.12: a stopped process group that becomes orphaned */
#include "apue.h"
static void sig_hup(int signo)
{
    printf("SIGHUP received, pid = %ld\n", (long)getpid());
    fflush(stdout);
}
static void pr_ids(const char *name)
{
    printf("%s: pid = %ld, ppid = %ld, pgrp = %ld, tpgrp = %ld\n", name, (long)getpid(),
           (long)getppid(), (long)getpgrp(), (long)tcgetpgrp(STDIN_FILENO));
    fflush(stdout);
}
int main(void)
{
    char c;
    pr_ids("parent");
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    if (pid > 0) {
        sleep(2);
        exit(0);                /* the child's group is now orphaned */
    }
    pr_ids("child");
    signal_restart(SIGHUP, sig_hup);
    kill(getpid(), SIGTSTP);
    pr_ids("child");
    if (read(STDIN_FILENO, &c, 1) != 1)
        printf("read error %d on controlling TTY\n", errno);
    return 0;
}
