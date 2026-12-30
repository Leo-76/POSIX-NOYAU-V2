/* Fig 16.16 and 16.19: client of the uptime servers */
#include "apue.h"
/* ruptime [-u] host [port]    -u: datagram service */
#include <netdb.h>
int main(int argc, char *argv[])
{
    int c, udp = 0;
    while ((c = getopt(argc, argv, "u")) != -1)
        udp |= c == 'u';
    if (optind >= argc)
        err_quit("usage: ruptime [-u] hostname [port]");
    const char *port = optind + 1 < argc ? argv[optind + 1] : "4000";
    char buf[MAXLINE];
    ssize_t n;
    if (!udp) {
        int fd = tcp_connect(argv[optind], port);
        if (fd < 0)
            err_sys("can't connect to %s", argv[optind]);
        while ((n = recv(fd, buf, sizeof buf, 0)) > 0)
            writen(STDOUT_FILENO, buf, n);
        if (n < 0)
            err_sys("recv error");
        return 0;
    }
    struct addrinfo hint = { .ai_socktype = SOCK_DGRAM }, *ai;
    int e = getaddrinfo(argv[optind], port, &hint, &ai);
    if (e != 0)
        err_quit("getaddrinfo error: %s", gai_strerror(e));
    int fd = socket(ai->ai_family, SOCK_DGRAM, 0);
    struct timeval tv = { 3, 0 };
    if (fd < 0 || connect(fd, ai->ai_addr, ai->ai_addrlen) < 0 ||
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv) < 0)
        err_sys("socket error");
    /* datagrams get lost: retry a few times */
    for (int i = 0; i < 3; i++) {
        if (send(fd, "", 1, 0) < 0)
            err_sys("send error");
        if ((n = recv(fd, buf, sizeof buf, 0)) >= 0) {
            writen(STDOUT_FILENO, buf, n);
            return 0;
        }
    }
    err_sys("no answer");
}
