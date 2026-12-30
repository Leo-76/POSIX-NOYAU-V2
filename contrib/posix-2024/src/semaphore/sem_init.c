/* sem_init - POSIX.1-2024, <semaphore.h> */
#include "px_semaphore.h"
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include "../pthread/futex.h"

int px_sem_init(px_sem_t *s, int pshared, unsigned value)
{
    (void)pshared;
    if (value > SEM_VALUE_MAX) {
        errno = EINVAL;
        return -1;
    }
    atomic_init(&s->value, value);
    atomic_init(&s->waiters, 0);
    return 0;
}
