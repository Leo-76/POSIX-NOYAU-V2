/* sem_post - POSIX.1-2024, <semaphore.h> */
#include "px_semaphore.h"
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include "../pthread/futex.h"

int px_sem_post(px_sem_t *s)
{
    unsigned v = atomic_load(&s->value);

    do
        if (v >= SEM_VALUE_MAX) {
            errno = EOVERFLOW;
            return -1;
        }
    while (!atomic_compare_exchange_weak(&s->value, &v, v + 1));
    if (atomic_load(&s->waiters) > 0)
        px_futex_wake(&s->value, 1);
    return 0;
}
