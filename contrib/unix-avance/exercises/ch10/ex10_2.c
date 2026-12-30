/* Ex. 10.2: sig2str */
#include "apue.h"
#define SIG2STR_MAX_LEN 32
static int my_sig2str(int signo, char *str)
{
    const char *n = sigabbrev_np(signo);
    if (n != NULL)
        snprintf(str, SIG2STR_MAX_LEN, "%s", n);
    else if (signo == SIGRTMIN)
        strcpy(str, "RTMIN");
    else if (signo == SIGRTMAX)
        strcpy(str, "RTMAX");
    else if (signo > SIGRTMIN && signo < SIGRTMAX)
        snprintf(str, SIG2STR_MAX_LEN, "RTMIN+%d", signo - SIGRTMIN);
    else {
        errno = EINVAL;
        return -1;
    }
    return 0;
}
int main(void)
{
    int sigs[] = { SIGHUP, SIGINT, SIGSEGV, SIGRTMIN, SIGRTMIN + 3, SIGRTMAX, 1000 };
    for (size_t i = 0; i < sizeof sigs / sizeof *sigs; i++) {
        char name[SIG2STR_MAX_LEN];
        printf("%d: %s\n", sigs[i], my_sig2str(sigs[i], name) == 0 ? name : "invalid");
    }
    return 0;
}
