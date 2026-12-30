/* Linux futex calls shared by the synchronisation objects. */
#include <errno.h>
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "futex.h"

int px_futex_wait(void *addr, unsigned expected, clockid_t clock, const struct timespec *deadline)
{
    int saved = errno, op = FUTEX_WAIT_BITSET, result = 0;

    if (deadline != NULL) {
        if (deadline->tv_nsec < 0 || deadline->tv_nsec >= 1000000000L)
            return EINVAL;
        if (deadline->tv_sec < 0)
            return ETIMEDOUT;
        if (clock == CLOCK_REALTIME)
            op |= FUTEX_CLOCK_REALTIME;
    }
    if (syscall(SYS_futex, addr, op, expected, deadline, NULL, FUTEX_BITSET_MATCH_ANY) != 0
        && errno == ETIMEDOUT)
        result = ETIMEDOUT;
    errno = saved;
    return result;
}

void px_futex_wake(void *addr, int count)
{
    int saved = errno;

    syscall(SYS_futex, addr, FUTEX_WAKE, count, NULL, NULL, 0);
    errno = saved;
}

int px_thread_id(void)
{
    static _Thread_local int id;
    static _Thread_local int pid;
    int now = (int)getpid();

    if (id == 0 || pid != now) {        /* recompute after fork */
        id = (int)syscall(SYS_gettid);
        pid = now;
    }
    return id;
}
