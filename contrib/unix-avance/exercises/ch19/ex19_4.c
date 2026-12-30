/* Ex. 19.4: read-only standard input, write-only output and error */
#include "apue.h"
int main(void)
{
    int fdm;
    pid_t pid = pty_fork(&fdm, NULL, 0, NULL, NULL);
    if (pid < 0) err_sys("pty_fork");
    if (pid == 0) {
        char name[64];
        if (ttyname_r(0, name, sizeof name) != 0) err_quit("ttyname");
        int r = open(name, O_RDONLY), w = open(name, O_WRONLY);
        if (r < 0 || w < 0 || dup2(r, 0) != 0 || dup2(w, 1) != 1 || dup2(w, 2) != 2)
            err_sys("reopen");
        close(r);
        close(w);
        const char *mode[] = { "read-only", "write-only", "read-write" };
        for (int fd = 0; fd < 3; fd++)
            printf("fd %d: %s\n", fd, mode[fcntl(fd, F_GETFL) & O_ACCMODE]);
        exit(0);
    }
    char buf[256];
    ssize_t n;
    while ((n = read(fdm, buf, sizeof buf)) > 0)
        writen(1, buf, n);
    waitpid(pid, NULL, 0);
    return 0;
}
