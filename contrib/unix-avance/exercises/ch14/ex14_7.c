/* Ex. 14.7: measure the capacity of a pipe with nonblocking writes */
#include "apue.h"
int main(void)
{
    int p[2];
    long total = 0;
    if (pipe(p) < 0) err_sys("pipe");
    set_fl(p[1], O_NONBLOCK);
    char c = 0;
    while (write(p[1], &c, 1) == 1)
        total++;
    if (errno != EAGAIN) err_sys("write");
    printf("capacity %ld bytes, PIPE_BUF %ld\n", total, fpathconf(p[1], _PC_PIPE_BUF));
    return 0;
}
