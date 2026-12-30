/* Fig 16.17, 16.18, 16.20, 16.22: uptime server, stream or datagram */
#include "apue.h"
/*
 * ruptimed [-d] [-u] [-x] [port]
 *   -d foreground   -u datagram   -x the command writes on the socket itself
 */
#include <netdb.h>
#include <syslog.h>
static const char *command = "/usr/bin/uptime";

static void run_stream(int fd, int direct)
{
    for (;;) {
        int cli = accept(fd, NULL, NULL);
        if (cli < 0) {
            if (errno == EINTR)
                continue;
            log_sys("accept error");
        }
        set_cloexec(cli);
        if (direct) {
            pid_t pid = fork();
            if (pid < 0)
                log_sys("fork error");
            if (pid == 0) {
                if (dup2(cli, 1) != 1 || dup2(cli, 2) != 2)
                    _exit(1);
                execl(command, "uptime", (char *)0);
                _exit(127);
            }
            close(cli);
            waitpid(pid, NULL, 0);
            continue;
        }
        char buf[MAXLINE];
        FILE *fp = popen(command, "r");
        if (fp == NULL) {
            int n = snprintf(buf, sizeof buf, "error: %s\n", strerror(errno));
            send(cli, buf, n, MSG_NOSIGNAL);
        } else {
            while (fgets(buf, sizeof buf, fp) != NULL)
                send(cli, buf, strlen(buf), MSG_NOSIGNAL);
            pclose(fp);
        }
        close(cli);
    }
}

static void run_dgram(int fd)
{
    for (;;) {
        struct sockaddr_storage from;
        socklen_t len = sizeof from;
        char buf[MAXLINE];
        if (recvfrom(fd, buf, sizeof buf, 0, (struct sockaddr *)&from, &len) < 0)
            log_sys("recvfrom error");
        size_t n = 0;
        FILE *fp = popen(command, "r");
        if (fp != NULL) {
            n = fread(buf, 1, sizeof buf, fp);
            pclose(fp);
        }
        if (n > 0)
            sendto(fd, buf, n, 0, (struct sockaddr *)&from, len);
    }
}

int main(int argc, char *argv[])
{
    int c, debug = 0, udp = 0, direct = 0;
    while ((c = getopt(argc, argv, "dux")) != -1)
        switch (c) {
        case 'd': debug = 1; break;
        case 'u': udp = 1; break;
        case 'x': direct = 1; break;
        default:  err_quit("usage: ruptimed [-dux] [port]");
        }
    const char *port = optind < argc ? argv[optind] : "4000";
    log_to_stderr = debug;
    if (!debug)
        daemonize("ruptimed");
    log_open("ruptimed", LOG_PID, LOG_DAEMON);
    int type = udp ? SOCK_DGRAM : SOCK_STREAM;
    struct addrinfo hint = { .ai_flags = AI_PASSIVE, .ai_socktype = type, .ai_family = AF_INET }, *ai;
    int e = getaddrinfo(NULL, port, &hint, &ai);
    if (e != 0)
        log_quit("getaddrinfo error: %s", gai_strerror(e));
    int fd = initserver(type, ai->ai_addr, ai->ai_addrlen, 10);
    if (fd < 0)
        log_sys("can't listen on port %s", port);
    set_cloexec(fd);
    if (udp)
        run_dgram(fd);
    else
        run_stream(fd, direct);
}
