/* pthread_mutex_timedlock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutex_timedlock(px_pthread_mutex_t *restrict m, const struct timespec *restrict deadline)
{
    return px_pthread_mutex_clocklock(m, CLOCK_REALTIME, deadline);
}
