/* Fig 8.12: output interleaves because of a race */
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
        err_sys("fork error");
    charatatime(pid == 0 ? "output from child\n" : "output from parent\n");
    if (pid > 0)
        waitpid(pid, NULL, 0);
    return 0;
}
