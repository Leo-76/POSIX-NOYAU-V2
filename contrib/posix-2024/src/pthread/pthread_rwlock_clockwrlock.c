/* pthread_rwlock_clockwrlock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_rwlock_clockwrlock(px_pthread_rwlock_t *restrict l, clockid_t clock,
                                  const struct timespec *restrict deadline)
{
    int err = 0, self = px_thread_id();

    px_pthread_mutex_lock(&l->lock);
    if (l->writer == self)
        err = EDEADLK;
    while (err == 0 && (l->writer != 0 || l->active > 0)) {
        l->waiting_writers++;
        err = px_pthread_cond_clockwait(&l->writers, &l->lock, clock, deadline);
        l->waiting_writers--;
    }
    if (err == 0)
        l->writer = self;
    px_pthread_mutex_unlock(&l->lock);
    return err;
}
