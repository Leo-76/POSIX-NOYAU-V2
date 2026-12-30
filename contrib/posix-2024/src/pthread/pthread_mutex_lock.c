/* pthread_mutex_lock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutex_lock(px_pthread_mutex_t *m)
{
    return px_pthread_mutex_clocklock(m, CLOCK_REALTIME, NULL);
}
