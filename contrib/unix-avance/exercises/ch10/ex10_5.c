/* Ex. 10.5: any number of timers on top of one itimer */
#include "apue.h"
#include <sys/time.h>
struct timer { struct timer *next; long long when; void (*fn)(int); int arg; };
static struct timer *timers;            /* sorted by expiry */

static long long now_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000000LL + t.tv_nsec / 1000;
}
static void arm(void)
{
    struct itimerval it = { 0 };
    if (timers != NULL) {
        long long d = timers->when - now_us();
        if (d < 1) d = 1;
        it.it_value.tv_sec = d / 1000000;
        it.it_value.tv_usec = d % 1000000;
    }
    setitimer(ITIMER_REAL, &it, NULL);
}
/* callbacks run from sigsuspend in run_timers, never from the handler */
static volatile sig_atomic_t fired;
static void on_alarm(int s) { fired = 1; }

static int timer_add(long msec, void (*fn)(int), int arg)
{
    struct timer *t = malloc(sizeof *t), **pp = &timers;
    if (t == NULL) return -1;
    *t = (struct timer){ NULL, now_us() + msec * 1000LL, fn, arg };
    while (*pp != NULL && (*pp)->when <= t->when)
        pp = &(*pp)->next;
    t->next = *pp;
    *pp = t;
    arm();
    return 0;
}
static void run_timers(void)
{
    sigset_t block, old;
    sigemptyset(&block);
    sigaddset(&block, SIGALRM);
    sigprocmask(SIG_BLOCK, &block, &old);
    while (timers != NULL) {
        arm();
        fired = 0;
        while (!fired)
            sigsuspend(&old);
        while (timers != NULL && timers->when <= now_us()) {
            struct timer *t = timers;
            timers = t->next;
            t->fn(t->arg);
            free(t);
        }
    }
    sigprocmask(SIG_SETMASK, &old, NULL);
}
static void say(int n) { printf("timer %d\n", n); fflush(stdout); }
int main(void)
{
    signal_restart(SIGALRM, on_alarm);
    timer_add(300, say, 3);
    timer_add(100, say, 1);
    timer_add(200, say, 2);
    run_timers();
    return 0;
}
