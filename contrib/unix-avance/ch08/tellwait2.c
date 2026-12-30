/* Fig 8.13: the race removed with TELL/WAIT */
#include "apue.h"
static void charatatime(const char *s)
{
    setbuf(stdout, NULL);
    for (; *s; s++)
        putc(*s, stdout);
}
int main(void)
{
    TELL_WAIT();
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    if (pid == 0) {
        WAIT_PARENT();
        charatatime("output from child\n");
    } else {
        charatatime("output from parent\n");
        TELL_CHILD(pid);
        waitpid(pid, NULL, 0);
    }
    return 0;
}
