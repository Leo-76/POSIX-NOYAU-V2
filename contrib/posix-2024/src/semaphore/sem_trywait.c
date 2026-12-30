/* sem_trywait - POSIX.1-2024, <semaphore.h> */
#include "px_semaphore.h"
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include "../pthread/futex.h"

int px_sem_trywait(px_sem_t *s)
{
    unsigned v = atomic_load(&s->value);

    while (v > 0)
        if (atomic_compare_exchange_weak(&s->value, &v, v - 1))
            return 0;
    errno = EAGAIN;
    return -1;
}
