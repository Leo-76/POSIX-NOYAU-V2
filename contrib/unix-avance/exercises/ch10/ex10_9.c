/* Ex. 10.9: print the mask looping only over the signals that are in it */
#include "apue.h"
static void print_mask(void)
{
    sigset_t set;
    if (sigprocmask(0, NULL, &set) < 0)
        err_sys("sigprocmask");
    unsigned long long bits;
    memcpy(&bits, &set, sizeof bits);       /* Linux: one bit per signal */
    for (; bits != 0; bits &= bits - 1) {   /* one turn per blocked signal */
        int s = __builtin_ctzll(bits) + 1;
        const char *n = sigabbrev_np(s);
        if (n) printf(" SIG%s", n); else printf(" %d", s);
    }
    putchar('\n');
}
int main(void)
{
    sigset_t s;
    sigemptyset(&s);
    sigaddset(&s, SIGINT);
    sigaddset(&s, SIGUSR1);
    sigaddset(&s, SIGTERM);
    sigprocmask(SIG_BLOCK, &s, NULL);
    print_mask();
    return 0;
}
