/* Ex. 15.7: what select and poll report when the other end of a pipe closes */
#include "apue.h"
#include <poll.h>
#include <sys/select.h>
static void look(const char *what, int fd, int writer)
{
    fd_set s;
    FD_ZERO(&s);
    FD_SET(fd, &s);
    struct timeval tv = { 0, 0 };
    int n = select(fd + 1, writer ? NULL : &s, writer ? &s : NULL, NULL, &tv);
    struct pollfd p = { fd, writer ? POLLOUT : POLLIN, 0 };
    poll(&p, 1, 0);
    printf("%s: select %d; poll%s%s%s%s\n", what, n, p.revents & POLLIN ? " POLLIN" : "",
           p.revents & POLLOUT ? " POLLOUT" : "", p.revents & POLLHUP ? " POLLHUP" : "",
           p.revents & POLLERR ? " POLLERR" : "");
}
int main(void)
{
    int a[2], b[2];
    if (pipe(a) < 0 || pipe(b) < 0) err_sys("pipe");
    close(a[1]);
    look("input, writer closed", a[0], 0);
    close(b[0]);
    look("output, reader closed", b[1], 1);
    return 0;
}
