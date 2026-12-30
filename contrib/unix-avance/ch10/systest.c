/* Fig 10.26: a caller of system() that catches SIGINT and SIGCHLD */
#include "apue.h"
static void sig_int(int signo) { ssize_t r = write(1, "caught SIGINT\n", 14); (void)r; }
static void sig_chld(int signo) { ssize_t r = write(1, "caught SIGCHLD\n", 15); (void)r; }
int main(int argc, char *argv[])
{
    signal_restart(SIGINT, sig_int);
    signal_restart(SIGCHLD, sig_chld);
    if (apue_system(argc > 1 ? argv[1] : "/bin/ed") < 0)
        err_sys("system() error");
    return 0;
}
