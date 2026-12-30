/* Client of the opend2 daemon.  usage: open2 [socket] < names */
#include "opend.h"

int main(int argc, char *argv[])
{
    int conn = cli_conn(argc > 1 ? argv[1] : CS_OPEN);
    if (conn < 0)
        err_sys("cli_conn error");
    char line[MAXLINE], buf[MAXLINE + 32];
    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = 0;
        int len = snprintf(buf, sizeof buf, "%s %s %d", CL_OPEN, line, O_RDONLY) + 1;
        if (writen(conn, buf, len) != len)
            err_sys("write error");
        int fd = recv_fd(conn, write);
        if (fd < 0)
            continue;
        ssize_t n;
        while ((n = read(fd, buf, sizeof buf)) > 0)
            if (writen(STDOUT_FILENO, buf, n) != n)
                err_sys("write error");
        close(fd);
    }
    return 0;
}
