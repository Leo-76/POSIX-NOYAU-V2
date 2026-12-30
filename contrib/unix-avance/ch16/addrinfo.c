/* Fig 16.9: print what getaddrinfo returns */
#include "apue.h"
#include <arpa/inet.h>
#include <netdb.h>
int main(int argc, char *argv[])
{
    if (argc < 2)
        err_quit("usage: addrinfo nodename [service]");
    struct addrinfo hint = { .ai_flags = AI_CANONNAME }, *list;
    int e = getaddrinfo(argv[1], argc > 2 ? argv[2] : NULL, &hint, &list);
    if (e != 0)
        err_quit("getaddrinfo error: %s", gai_strerror(e));
    for (struct addrinfo *a = list; a; a = a->ai_next) {
        char host[NI_MAXHOST], serv[NI_MAXSERV];
        if (getnameinfo(a->ai_addr, a->ai_addrlen, host, sizeof host, serv, sizeof serv,
                        NI_NUMERICHOST | NI_NUMERICSERV) != 0)
            continue;
        printf("family %s type %s protocol %d address %s port %s%s%s\n",
               a->ai_family == AF_INET ? "inet" : a->ai_family == AF_INET6 ? "inet6" : "other",
               a->ai_socktype == SOCK_STREAM ? "stream" : a->ai_socktype == SOCK_DGRAM ? "datagram" : "other",
               a->ai_protocol, host, serv, a->ai_canonname ? " canonical " : "",
               a->ai_canonname ? a->ai_canonname : "");
    }
    freeaddrinfo(list);
    return 0;
}
