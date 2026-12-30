/* Fig 8.1: child and parent have their own copies of memory */
#include "apue.h"
int globvar = 6;
int main(void)
{
    int var = 88;
    if (write(STDOUT_FILENO, "a write to stdout\n", 18) != 18)
        err_sys("write error");
    printf("before fork\n");        /* duplicated if stdout is not a terminal */
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    if (pid == 0) {
        globvar++;
        var++;
    } else {
        waitpid(pid, NULL, 0);
    }
    printf("pid = %ld, glob = %d, var = %d\n", (long)getpid(), globvar, var);
    return 0;
}
