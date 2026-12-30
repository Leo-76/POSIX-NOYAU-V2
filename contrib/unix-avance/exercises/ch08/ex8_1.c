/* Ex. 8.1: simulate an exit() that closes standard output after vfork */
#include "apue.h"
int main(void)
{
    static char report[64];
    pid_t pid = vfork();
    if (pid < 0)
        err_sys("vfork");
    if (pid == 0) {
        fclose(stdout);     /* what a flushing and closing exit() would do */
        _exit(0);
    }
    errno = 0;
    int r = printf("parent\n");
    if (r >= 0)
        r = fflush(stdout) == EOF ? -1 : r;
    int n = snprintf(report, sizeof report, "printf returned %d (errno %s)\n", r, strerrorname_np(errno));
    writen(STDERR_FILENO, report, n);
    return 0;
}
