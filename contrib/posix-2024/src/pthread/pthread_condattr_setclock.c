/* pthread_condattr_setclock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_condattr_setclock(px_pthread_condattr_t *a, clockid_t value)
{
    if (!(value == CLOCK_REALTIME || value == CLOCK_MONOTONIC))
        return EINVAL;
    a->clock = value;
    return 0;
}
