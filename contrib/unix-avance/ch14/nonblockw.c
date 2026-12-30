/* Fig 14.1: a large nonblocking write, done by busy polling */
#include "apue.h"
static char buf[500000];
int main(void)
{
    ssize_t ntowrite = read(STDIN_FILENO, buf, sizeof buf), nwrite;
    if (ntowrite < 0)
        err_sys("read error");
    fprintf(stderr, "read %zd bytes\n", ntowrite);
    set_fl(STDOUT_FILENO, O_NONBLOCK);
    for (char *p = buf; ntowrite > 0; ) {
        errno = 0;
        nwrite = write(STDOUT_FILENO, p, ntowrite);
        fprintf(stderr, "nwrite = %zd, errno = %d\n", nwrite, errno);
        if (nwrite > 0) {
            p += nwrite;
            ntowrite -= nwrite;
        }
    }
    clr_fl(STDOUT_FILENO, O_NONBLOCK);
    return 0;
}
