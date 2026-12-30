/* POSIX per-process timers over the kernel interface. SIGEV_THREAD notifications are delivered by
 * one host thread per timer that waits for a reserved real-time signal. */
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
typedef struct { int id, threaded; pthread_t thread; pid_t tid; void (*fn)(union sigval); union sigval value; sem_t ready; volatile int quit; } Timer;
#define TIMER_SIGNAL (SIGRTMAX - 2)
static void *notifier(void *p) {
    Timer *t = p;
    t->tid = (pid_t)syscall(SYS_gettid);
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, TIMER_SIGNAL);
    sem_post(&t->ready);
    for (;;) {
        siginfo_t info;
        if (sigwaitinfo(&set, &info) < 0) continue;
        if (t->quit) break;
        if (info.si_code == SI_TIMER) t->fn(t->value);
    }
    return NULL;
}
int timer_create(clockid_t clock, struct sigevent *restrict ev, timer_t *restrict out) {
    Timer *t = calloc(1, sizeof *t);
    if (!t) { errno = EAGAIN; return -1; }
    struct sigevent e;
    if (ev) e = *ev;
    else { memset(&e, 0, sizeof e); e.sigev_notify = SIGEV_SIGNAL; e.sigev_signo = SIGALRM; }
    if (e.sigev_notify == SIGEV_THREAD) {
        t->threaded = 1; t->fn = e.sigev_notify_function; t->value = e.sigev_value;
        sigset_t all, old;
        sigfillset(&all);
        sem_init(&t->ready, 0, 0);
        pthread_sigmask(SIG_BLOCK, &all, &old);        /* the helper thread inherits a full mask */
        int err = pthread_create(&t->thread, NULL, notifier, t);
        pthread_sigmask(SIG_SETMASK, &old, NULL);
        if (err) { free(t); errno = err; return -1; }
        while (sem_wait(&t->ready)) {}
        memset(&e, 0, sizeof e);
        e.sigev_notify = SIGEV_THREAD_ID; e.sigev_signo = TIMER_SIGNAL; e._sigev_un._tid = t->tid;
    } else if (!ev) e.sigev_value.sival_ptr = NULL;
    if (syscall(SYS_timer_create, clock, &e, &t->id)) {
        int err = errno;
        if (t->threaded) { t->quit = 1; pthread_kill(t->thread, TIMER_SIGNAL); pthread_join(t->thread, NULL); }
        free(t);
        errno = err;
        return -1;
    }
    /* without an explicit sigevent the signal value is the timer ID */
    if (!ev) {
        syscall(SYS_timer_delete, t->id);
        e.sigev_value.sival_ptr = t;
        if (syscall(SYS_timer_create, clock, &e, &t->id)) { free(t); return -1; }
    }
    *out = (timer_t)t;
    return 0;
}
int timer_delete(timer_t id) {
    Timer *t = (Timer *)id;
    int r = (int)syscall(SYS_timer_delete, t->id);
    if (r) return r;
    if (t->threaded) {
        t->quit = 1;
        if (pthread_equal(pthread_self(), t->thread)) return 0;   /* deleted from its own notification: cannot join */
        pthread_kill(t->thread, TIMER_SIGNAL);
        pthread_join(t->thread, NULL);
        sem_destroy(&t->ready);
    }
    free(t);
    return 0;
}
int timer_settime(timer_t id, int flags, const struct itimerspec *restrict v, struct itimerspec *restrict old) {
    return (int)syscall(SYS_timer_settime, ((Timer *)id)->id, flags, v, old);
}
int timer_gettime(timer_t id, struct itimerspec *v) { return (int)syscall(SYS_timer_gettime, ((Timer *)id)->id, v); }
int timer_getoverrun(timer_t id) { return (int)syscall(SYS_timer_getoverrun, ((Timer *)id)->id); }
