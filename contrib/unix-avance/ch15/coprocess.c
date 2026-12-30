/* Fig 15.18: drive a coprocess through two pipes */
#include "apue.h"
#include <libgen.h>
int main(int argc, char *argv[])
{
    char self[PATH_MAX], path[PATH_MAX + 16], line[MAXLINE];
    int to[2], from[2];
    snprintf(self, sizeof self, "%s", argv[0]);
    snprintf(path, sizeof path, "%s/%s", dirname(self), argc > 1 ? argv[1] : "add2");
    signal_restart(SIGPIPE, SIG_IGN);
    if (pipe(to) < 0 || pipe(from) < 0)
        err_sys("pipe error");
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    if (pid == 0) {
        if (dup2(to[0], 0) != 0 || dup2(from[1], 1) != 1)
            err_sys("dup2 error");
        close(to[0]); close(to[1]); close(from[0]); close(from[1]);
        execl(path, path, (char *)0);
        err_sys("execl error");
    }
    close(to[0]);
    close(from[1]);
    while (fgets(line, MAXLINE, stdin) != NULL) {
        ssize_t n = (ssize_t)strlen(line);
        if (writen(to[1], line, n) != n)
            err_sys("write error to pipe");
        if ((n = read(from[0], line, MAXLINE - 1)) < 0)
            err_sys("read error from pipe");
        if (n == 0) {
            err_msg("child closed pipe");
            break;
        }
        line[n] = 0;
        fputs(line, stdout);
    }
    return 0;
}
