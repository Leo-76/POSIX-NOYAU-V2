/* pthread_cond_clockwait - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

/* A zero-initialised condition variable uses CLOCK_REALTIME (value 0). */
int px_pthread_cond_clockwait(px_pthread_cond_t *restrict c, px_pthread_mutex_t *restrict m,
                              clockid_t clock, const struct timespec *restrict deadline)
{
    unsigned seq;
    int err, locked;

    if (deadline != NULL && (deadline->tv_nsec < 0 || deadline->tv_nsec >= 1000000000L))
        return EINVAL;
    seq = atomic_load(&c->seq);
    err = px_pthread_mutex_unlock(m);
    if (err != 0)
        return err;
    err = px_futex_wait(&c->seq, seq, clock, deadline);
    locked = px_pthread_mutex_lock(m);
    return locked != 0 ? locked : err;
}
