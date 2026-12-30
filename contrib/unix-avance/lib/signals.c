/* abort() and sleep() as built in Figures 10.25 and 10.29. */
#include "apue.h"

_Noreturn void apue_abort(void)
{
    struct sigaction sa;
    sigset_t mask;
    sigaction(SIGABRT, NULL, &sa);
    if (sa.sa_handler == SIG_IGN) {     /* ignoring abort is not allowed */
        sa.sa_handler = SIG_DFL;
        sigaction(SIGABRT, &sa, NULL);
    }
    if (sa.sa_handler == SIG_DFL)
        fflush(NULL);
    sigfillset(&mask);
    sigdelset(&mask, SIGABRT);
    sigprocmask(SIG_SETMASK, &mask, NULL);
    raise(SIGABRT);
    /* a handler returned: flush, restore the default and raise again */
    fflush(NULL);
    sa.sa_handler = SIG_DFL;
    sigaction(SIGABRT, &sa, NULL);
    sigprocmask(SIG_SETMASK, &mask, NULL);
    raise(SIGABRT);
    _exit(127);
}

static void on_alarm(int signo) { (void)signo; }

/* no race, and neither the caller's handler, mask nor alarm are lost */
unsigned int apue_sleep(unsigned int seconds)
{
    struct sigaction act = { .sa_handler = on_alarm }, old;
    sigset_t block, omask, wait;
    sigemptyset(&act.sa_mask);
    sigaction(SIGALRM, &act, &old);
    sigemptyset(&block);
    sigaddset(&block, SIGALRM);
    sigprocmask(SIG_BLOCK, &block, &omask);
    unsigned int prev = alarm(0);
    unsigned int mine = prev && prev < seconds ? prev : seconds;
    time_t start = time(NULL);
    if (mine) {
        alarm(mine);
        wait = omask;
        sigdelset(&wait, SIGALRM);
        sigsuspend(&wait);
    }
    unsigned int left = alarm(0) + (seconds - mine);
    unsigned int elapsed = (unsigned int)(time(NULL) - start);
    sigaction(SIGALRM, &old, NULL);
    sigprocmask(SIG_SETMASK, &omask, NULL);
    if (prev)
        alarm(prev > elapsed ? prev - elapsed : 1);
    return left;
}
