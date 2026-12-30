/* Fig 1.4 / 3.5: copy stdin to stdout with read and write */
#include "apue.h"
int main(int argc, char *argv[])
{
    size_t size = argc > 1 ? (size_t)atol(argv[1]) : 4096;   /* Fig 3.6: try other sizes */
    char *buf = malloc(size ? size : 1);
    if (buf == NULL || size == 0)
        err_quit("bad buffer size");
    ssize_t n;
    while ((n = read(STDIN_FILENO, buf, size)) > 0)
        if (writen(STDOUT_FILENO, buf, n) != n)
            err_sys("write error");
    if (n < 0)
        err_sys("read error");
    return 0;
}
