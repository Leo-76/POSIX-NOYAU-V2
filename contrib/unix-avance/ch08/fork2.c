/* Fig 8.8: fork twice so init reaps the grandchild */
#include "apue.h"
int main(void)
{
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    if (pid == 0) {
        if ((pid = fork()) < 0)
            err_sys("fork error");
        if (pid > 0)
            exit(0);
        sleep(1);
        printf("second child, parent pid = %ld\n", (long)getppid());
        exit(0);
    }
    if (waitpid(pid, NULL, 0) != pid)
        err_sys("waitpid error");
    return 0;
}
