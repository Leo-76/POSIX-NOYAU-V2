/* Ex. 8.2: returning from the function that called vfork corrupts the parent */
#include "apue.h"
/* Undefined behaviour on purpose. It runs in a throwaway process so that the
 * damage can be observed; what happens depends on compiler and libc. */
static __attribute__((noinline)) void f(void)
{
    if (vfork() < 0)
        err_sys("vfork");
    /* both processes return: the child destroys the frame the parent needs */
}
static __attribute__((noinline)) void clobber(void)
{
    volatile char junk[256];
    for (int i = 0; i < 256; i++)
        junk[i] = 1;
    (void)junk[0];
}
int main(void)
{
    int status;
    pid_t pid = fork();
    if (pid == 0) {
        f();
        clobber();
        _exit(0);
    }
    if (pid < 0 || waitpid(pid, &status, 0) < 0)
        err_sys("fork");
    printf("experiment ended: ");
    pr_exit(status);
    return 0;
}
