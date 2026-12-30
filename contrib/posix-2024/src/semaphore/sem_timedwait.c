/* sem_timedwait - POSIX.1-2024, <semaphore.h> */
#include "px_semaphore.h"
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include "../pthread/futex.h"

int px_sem_timedwait(px_sem_t *restrict s, const struct timespec *restrict deadline)
{
    return px_sem_clockwait(s, CLOCK_REALTIME, deadline);
}
