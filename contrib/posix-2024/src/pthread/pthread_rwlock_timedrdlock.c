/* pthread_rwlock_timedrdlock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_rwlock_timedrdlock(px_pthread_rwlock_t *restrict l, const struct timespec *restrict deadline)
{
    return px_pthread_rwlock_clockrdlock(l, CLOCK_REALTIME, deadline);
}
