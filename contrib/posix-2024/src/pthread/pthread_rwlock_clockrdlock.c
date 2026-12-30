/* pthread_rwlock_clockrdlock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

/* Readers have preference, so a thread may take the same read lock twice. */
int px_pthread_rwlock_clockrdlock(px_pthread_rwlock_t *restrict l, clockid_t clock,
                                  const struct timespec *restrict deadline)
{
    int err = 0;

    px_pthread_mutex_lock(&l->lock);
    if (l->writer == px_thread_id())
        err = EDEADLK;
    while (err == 0 && l->writer != 0)
        err = px_pthread_cond_clockwait(&l->readers, &l->lock, clock, deadline);
    if (err == 0)
        l->active++;
    px_pthread_mutex_unlock(&l->lock);
    return err;
}
