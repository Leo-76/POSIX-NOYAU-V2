/* Client of opend1: reads file names, prints their contents (17.18, 17.19). */
#include "opend.h"
#include <libgen.h>

static char server[PATH_MAX];

static int csopen(const char *name, int oflag)
{
    static int conn = -1;
    if (conn < 0) {
        int fd[2];
        if (fd_pipe(fd) < 0)
            err_sys("fd_pipe error");
        pid_t pid = fork();
        if (pid < 0)
            err_sys("fork error");
        if (pid == 0) {
            close(fd[0]);
            if (dup2(fd[1], 0) != 0 || dup2(fd[1], 1) != 1)
                err_sys("dup2 error");
            execl(server, "opend1", (char *)0);
            err_sys("execl error");
        }
        close(fd[1]);
        conn = fd[0];
    }
    char req[MAXLINE];
    int len = snprintf(req, sizeof req, "%s %s %d", CL_OPEN, name, oflag) + 1;
    if (writen(conn, req, len) != len)
        err_sys("write error to server");
    return recv_fd(conn, write);
}

int main(int argc, char *argv[])
{
    char self[PATH_MAX], line[MAXLINE], buf[MAXLINE];
    ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1);
    if (n < 0)
        err_sys("readlink error");
    self[n] = 0;
    snprintf(server, sizeof server, "%.*s/opend1", PATH_MAX - 16, dirname(self));
    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = 0;
        int fd = csopen(line, O_RDONLY);
        if (fd < 0)
            continue;               /* the server's message is already printed */
        while ((n = read(fd, buf, sizeof buf)) > 0)
            if (writen(STDOUT_FILENO, buf, n) != n)
                err_sys("write error");
        if (n < 0)
            err_sys("read error");
        close(fd);
    }
    return 0;
}
