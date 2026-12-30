/*
 * Look at and manage the print queue (exercises 21.4, 21.5, 21.6).
 *   printq [-s socket] status | cancel ID | move ID PRINTER
 */
#include "ipp.h"
#include <sys/un.h>

int main(int argc, char *argv[])
{
    const char *path = "/var/spool/apue/control";
    int c;
    while ((c = getopt(argc, argv, "s:")) != -1)
        if (c == 's')
            path = optarg;
        else
            err_quit("usage: printq [-s socket] status | cancel ID | move ID PRINTER");
    if (optind >= argc)
        err_quit("usage: printq [-s socket] status | cancel ID | move ID PRINTER");
    char line[256] = "";
    size_t len = 0;
    for (int i = optind; i < argc && len < sizeof line - 1; i++)
        len += (size_t)snprintf(line + len, sizeof line - len, "%s%s", i > optind ? " " : "", argv[i]);
    int fd = cli_conn(path);
    if (fd < 0)
        err_sys("can't reach the spooler at %s", path);
    size_t n = strlen(line);
    if (writen(fd, line, n) != (ssize_t)n || shutdown(fd, SHUT_WR) < 0)
        err_sys("write error");
    char buf[4096];
    ssize_t r;
    int failed = 0, first = 1;
    while ((r = read(fd, buf, sizeof buf)) > 0) {
        if (first)
            failed = r >= 6 && memcmp(buf, "error:", 6) == 0;
        first = 0;
        writen(STDOUT_FILENO, buf, r);
    }
    return failed || r < 0;
}
