/* Ex. 8.4: child writes first, and the parent does not leave before it is done */
#include "apue.h"
static void charatatime(const char *s)
{
    setbuf(stdout, NULL);
    for (; *s; s++)
        putc(*s, stdout);
}
int main(void)
{
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork");
    if (pid == 0) {
        charatatime("output from child\n");
        _exit(0);
    }
    if (waitpid(pid, NULL, 0) < 0)     /* orders the two and keeps the shell waiting */
        err_sys("waitpid");
    charatatime("output from parent\n");
    return 0;
}
