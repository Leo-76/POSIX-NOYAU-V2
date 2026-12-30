/* Ex. 16.4: ask a host how many processes it is running */
#include "apue.h"
/* ex16_4 serve port | ex16_4 ask host port */
#include <arpa/inet.h>
#include <ctype.h>
#include <dirent.h>
static long count_processes(void)
{
    DIR *dp = opendir("/proc");
    if (dp == NULL) return -1;
    long n = 0;
    for (struct dirent *d; (d = readdir(dp)) != NULL; )
        n += isdigit((unsigned char)d->d_name[0]) != 0;
    closedir(dp);
    return n;
}
int main(int argc, char *argv[])
{
    if (argc == 3 && strcmp(argv[1], "serve") == 0) {
        struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(atoi(argv[2])),
                                 .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
        int fd = initserver(SOCK_STREAM, (struct sockaddr *)&a, sizeof a, 10);
        if (fd < 0) err_sys("listen");
        for (;;) {
            int c = accept(fd, NULL, NULL);
            if (c < 0) continue;
            char buf[32];
            int n = snprintf(buf, sizeof buf, "%ld\n", count_processes());
            send(c, buf, n, MSG_NOSIGNAL);
            close(c);
        }
    }
    if (argc != 4 || strcmp(argv[1], "ask") != 0)
        err_quit("usage: ex16_4 serve port | ask host port");
    int fd = tcp_connect(argv[2], argv[3]);
    if (fd < 0) err_sys("connect");
    char buf[32];
    ssize_t n = read(fd, buf, sizeof buf - 1);
    if (n <= 0) err_quit("no answer");
    buf[n] = 0;
    printf("processes: %s", buf);
    return 0;
}
