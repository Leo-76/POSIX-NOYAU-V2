/* Ex. 16.3 and 16.5: several endpoints at once, without waiting for uptime */
#include "apue.h"
/* ex16_3 port [port...] : serves on 127.0.0.1; children are reaped by the kernel */
#include <arpa/inet.h>
#include <poll.h>
int main(int argc, char *argv[])
{
    if (argc < 2 || argc > 17) err_quit("usage: ex16_3 port [port...]");
    struct pollfd p[16];
    int n = argc - 1;
    for (int i = 0; i < n; i++) {
        struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(atoi(argv[i + 1])),
                                 .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
        p[i].fd = initserver(SOCK_STREAM, (struct sockaddr *)&a, sizeof a, 10);
        p[i].events = POLLIN;
        if (p[i].fd < 0) err_sys("port %s", argv[i + 1]);
        set_cloexec(p[i].fd);
    }
    signal_restart(SIGCHLD, SIG_IGN);
    for (;;) {
        if (poll(p, n, -1) < 0) {
            if (errno == EINTR) continue;
            err_sys("poll");
        }
        for (int i = 0; i < n; i++) {
            if (!(p[i].revents & POLLIN)) continue;
            int c = accept(p[i].fd, NULL, NULL);
            if (c < 0) continue;
            pid_t pid = fork();
            if (pid == 0) {
                dup2(c, 1);
                dup2(c, 2);
                if (c > 2) close(c);
                execl("/usr/bin/uptime", "uptime", (char *)0);
                _exit(127);
            }
            if (pid < 0) err_ret("fork");
            close(c);
        }
    }
}
