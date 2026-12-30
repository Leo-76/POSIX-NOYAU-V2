/* Per-process timers and CPU-time clocks, on the Linux system calls. */
#include <errno.h>
#include <signal.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "px_time.h"

int px_clock_getcpuclockid(pid_t pid, clockid_t *id)
{
    clockid_t clock = pid == 0 ? CLOCK_PROCESS_CPUTIME_ID : (clockid_t)((~(unsigned)pid << 3) | 2);
    int saved = errno, error = 0;

    if (syscall(SYS_clock_getres, clock, NULL) != 0)
        error = errno == EINVAL ? ESRCH : errno;
    errno = saved;
    if (error == 0)
        *id = clock;
    return error;
}

/* The kernel identifies timers by an int. SIGEV_THREAD is not supported. */
int px_timer_create(clockid_t clock, struct sigevent *restrict event, px_timer_t *restrict id)
{
    int kernel;

    if (event != NULL && event->sigev_notify == SIGEV_THREAD) {
        errno = ENOTSUP;
        return -1;
    }
    if (syscall(SYS_timer_create, clock, event, &kernel) != 0)
        return -1;
    *id = kernel;
    return 0;
}

int px_timer_delete(px_timer_t id)
{
    return (int)syscall(SYS_timer_delete, id);
}

int px_timer_settime(px_timer_t id, int flags, const struct itimerspec *restrict value,
                     struct itimerspec *restrict old)
{
    return (int)syscall(SYS_timer_settime, id, flags, value, old);
}

int px_timer_gettime(px_timer_t id, struct itimerspec *value)
{
    return (int)syscall(SYS_timer_gettime, id, value);
}

int px_timer_getoverrun(px_timer_t id)
{
    return (int)syscall(SYS_timer_getoverrun, id);
}
