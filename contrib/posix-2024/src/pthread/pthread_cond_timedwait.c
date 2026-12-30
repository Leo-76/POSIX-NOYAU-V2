/* pthread_cond_timedwait - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_cond_timedwait(px_pthread_cond_t *restrict c, px_pthread_mutex_t *restrict m,
                              const struct timespec *restrict deadline)
{
    return px_pthread_cond_clockwait(c, m, c->clock, deadline);
}
