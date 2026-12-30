/* sem_clockwait - POSIX.1-2024, <semaphore.h> */
#include "px_semaphore.h"
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include "../pthread/futex.h"

int px_sem_clockwait(px_sem_t *restrict s, clockid_t clock, const struct timespec *restrict deadline)
{
    for (;;) {
        int err, saved = errno;

        if (px_sem_trywait(s) == 0) {
            errno = saved;
            return 0;
        }
        errno = saved;
        atomic_fetch_add(&s->waiters, 1);
        err = px_futex_wait(&s->value, 0, clock, deadline);
        atomic_fetch_sub(&s->waiters, 1);
        if (err != 0) {
            errno = err;
            return -1;
        }
    }
}
