/* Open server, version 1: child of the client, talks over fd_pipe (17.20-17.24). */
#include "opend.h"

static const char *pathname;
static int oflag;
static char errmsg[MAXLINE];

static int cli_args(int argc, char **argv)
{
    if (argc != 3 || strcmp(argv[0], CL_OPEN) != 0) {
        snprintf(errmsg, sizeof errmsg, "usage: <pathname> <oflag>\n");
        return -1;
    }
    pathname = argv[1];
    oflag = atoi(argv[2]);
    return 0;
}

static void handle_request(char *buf, ssize_t nread, int fd)
{
    int newfd;
    if (buf[nread - 1] != 0) {
        snprintf(errmsg, sizeof errmsg, "request not null terminated\n");
        send_err(fd, -1, errmsg);
    } else if (buf_args(buf, cli_args) < 0) {
        send_err(fd, -1, errmsg);
    } else if ((newfd = open(pathname, oflag)) < 0) {
        snprintf(errmsg, sizeof errmsg, "can't open %s: %s\n", pathname, strerror(errno));
        send_err(fd, -1, errmsg);
    } else {
        if (send_fd(fd, newfd) < 0)
            err_sys("send_fd error");
        close(newfd);
    }
}

int main(void)
{
    char buf[MAXLINE];
    for (;;) {
        ssize_t n = read(STDIN_FILENO, buf, sizeof buf);
        if (n < 0)
            err_sys("read error on stream pipe");
        if (n == 0)
            break;
        handle_request(buf, n, STDOUT_FILENO);
    }
    return 0;
}
