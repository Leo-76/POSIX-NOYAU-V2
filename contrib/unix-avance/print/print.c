/*
 * Submit a file to the print spooler (Chapter 21, exercises 21.2 and 21.6).
 *   print [-t2lr] [-P printer] [-s host] [-p port] file
 *   -t plain text  -2 double sided  -l landscape  -r portrait
 */
#include "ipp.h"
#include <arpa/inet.h>
#include <libgen.h>
#include <pwd.h>

int main(int argc, char *argv[])
{
    const char *host = "localhost", *port = "13000";
    const char *printer = "";
    uint32_t flags = 0;
    int c;
    while ((c = getopt(argc, argv, "t2lrP:s:p:")) != -1)
        switch (c) {
        case 't': flags |= PR_TEXT; break;
        case '2': flags |= PR_DUPLEX; break;
        case 'l': flags |= PR_LANDSCAPE; break;
        case 'r': flags |= PR_PORTRAIT; break;
        case 'P': printer = optarg; break;
        case 's': host = optarg; break;
        case 'p': port = optarg; break;
        default:  err_quit("usage: print [-t2lr] [-P printer] [-s host] [-p port] file");
        }
    if (argc - optind != 1)
        err_quit("usage: print [-t2lr] [-P printer] [-s host] [-p port] file");

    struct stat st;
    int fd = open(argv[optind], O_RDONLY);
    if (fd < 0 || fstat(fd, &st) < 0)
        err_sys("can't open %s", argv[optind]);
    if (!S_ISREG(st.st_mode))
        err_quit("%s must be a regular file", argv[optind]);
    if (st.st_size > UINT32_MAX)
        err_quit("file too large");

    int sock = tcp_connect(host, port);
    if (sock < 0)
        err_sys("can't contact %s:%s", host, port);

    struct printreq req;
    memset(&req, 0, sizeof req);
    struct passwd *pw = getpwuid(geteuid());
    snprintf(req.usernm, sizeof req.usernm, "%s", pw ? pw->pw_name : "unknown");
    snprintf(req.jobnm, sizeof req.jobnm, "%s", basename(argv[optind]));
    req.size = htonl((uint32_t)st.st_size);
    snprintf(req.printer, sizeof req.printer, "%s", printer);
    req.flags = htonl(flags);
    if (writen(sock, &req, sizeof req) != sizeof req)
        err_sys("can't write request");

    char buf[MAXLINE];
    ssize_t n;
    while ((n = read(fd, buf, sizeof buf)) > 0)
        if (writen(sock, buf, n) != n)
            err_sys("can't send file");
    if (n < 0)
        err_sys("read error");

    struct printresp res;
    if (readn(sock, &res, sizeof res) != sizeof res)
        err_quit("no response from the spooler");
    res.msg[sizeof res.msg - 1] = 0;
    if (res.retcode != 0)
        err_exit((int)ntohl(res.retcode), "rejected: %s", res.msg);
    printf("job ID %u: %s\n", ntohl(res.jobid), res.msg);
    return 0;
}
