/* pthread_mutex_clocklock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

/* state: 0 free, 1 held, 2 held with possible waiters. */
int px_pthread_mutex_clocklock(px_pthread_mutex_t *restrict m, clockid_t clock,
                               const struct timespec *restrict deadline)
{
    int self = 0, expected = 0;

    if (m->type != PTHREAD_MUTEX_NORMAL) {
        self = px_thread_id();
        if (atomic_load(&m->state) != 0 && m->owner == self) {
            if (m->type != PTHREAD_MUTEX_RECURSIVE)
                return EDEADLK;
            if (m->count == INT_MAX)
                return EAGAIN;
            m->count++;
            return 0;
        }
    }
    if (!atomic_compare_exchange_strong(&m->state, &expected, 1)) {
        while (atomic_exchange(&m->state, 2) != 0) {
            int err = px_futex_wait(&m->state, 2, clock, deadline);

            if (err != 0)
                return err;
        }
    }
    if (m->type != PTHREAD_MUTEX_NORMAL) {
        m->owner = self;
        m->count = 1;
    }
    return 0;
}
