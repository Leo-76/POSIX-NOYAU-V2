/* sem_wait - POSIX.1-2024, <semaphore.h> */
#include "px_semaphore.h"
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include "../pthread/futex.h"

int px_sem_wait(px_sem_t *s)
{
    return px_sem_clockwait(s, CLOCK_REALTIME, NULL);
}
