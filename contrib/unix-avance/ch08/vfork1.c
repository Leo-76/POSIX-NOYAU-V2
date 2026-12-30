/* Fig 8.3: vfork borrows the parent's memory (undefined by POSIX, shown on Linux) */
#include "apue.h"
int globvar = 6;
int main(void)
{
    volatile int var = 88;
    printf("before vfork\n");
    fflush(stdout);
    pid_t pid = vfork();
    if (pid < 0)
        err_sys("vfork error");
    if (pid == 0) {
        globvar++;
        var++;
        _exit(0);
    }
    printf("pid = %ld, glob = %d, var = %d\n", (long)getpid(), globvar, var);
    return 0;
}
