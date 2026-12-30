/* Ex. 16.6: enable and disable signal driven I/O on a socket */
#include "apue.h"
static int async_enable(int fd)
{
    if (fcntl(fd, F_SETOWN, getpid()) < 0) return -1;
    int fl = fcntl(fd, F_GETFL);
    return fl < 0 ? -1 : fcntl(fd, F_SETFL, fl | O_ASYNC);
}
static int async_disable(int fd)
{
    int fl = fcntl(fd, F_GETFL);
    return fl < 0 ? -1 : fcntl(fd, F_SETFL, fl & ~O_ASYNC);
}
static volatile sig_atomic_t got;
static void on_io(int s) { got++; }
int main(void)
{
    int fd[2];
    if (socketpair(AF_UNIX, SOCK_DGRAM, 0, fd) < 0) err_sys("socketpair");
    signal_restart(SIGIO, on_io);
    if (async_enable(fd[0]) < 0 || write(fd[1], "a", 1) != 1) err_sys("enable");
    sleep_us(100000);
    int on = got;
    if (async_disable(fd[0]) < 0 || write(fd[1], "b", 1) != 1) err_sys("disable");
    sleep_us(100000);
    printf("signals while enabled: %s, after disabling: %d\n", on > 0 ? "yes" : "no", (int)got - on);
    return 0;
}
