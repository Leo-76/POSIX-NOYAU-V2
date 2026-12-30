/* Fig 18.21: try the raw and cbreak terminal modes */
#include "apue.h"
static void sig_catch(int signo)
{
    printf("signal caught\n");
    tty_reset(STDIN_FILENO);
    exit(0);
}
int main(void)
{
    char c;
    ssize_t n;
    if (signal_restart(SIGINT, sig_catch) == SIG_ERR || signal_restart(SIGQUIT, sig_catch) == SIG_ERR ||
        signal_restart(SIGTERM, sig_catch) == SIG_ERR)
        err_sys("signal error");
    if (tty_raw(STDIN_FILENO) < 0)
        err_sys("tty_raw error");
    printf("Enter raw mode characters, terminate with DELETE\n");
    fflush(stdout);
    while ((n = read(STDIN_FILENO, &c, 1)) == 1) {
        if ((c &= 255) == 0177)
            break;
        printf("%o\r\n", (unsigned char)c);
        fflush(stdout);
    }
    if (tty_reset(STDIN_FILENO) < 0 || n <= 0)
        err_sys("tty_reset or read error");
    if (tty_cbreak(STDIN_FILENO) < 0)
        err_sys("tty_cbreak error");
    printf("\nEnter cbreak mode characters, terminate with SIGINT\n");
    fflush(stdout);
    while ((n = read(STDIN_FILENO, &c, 1)) == 1) {
        printf("%o\n", (unsigned char)c);
        fflush(stdout);
    }
    tty_reset(STDIN_FILENO);
    if (n <= 0)
        err_sys("read error");
    return 0;
}
