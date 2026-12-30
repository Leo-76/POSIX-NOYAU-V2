/* pthread_mutex_consistent - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

/* Robust mutexes are not supported, so no mutex is ever inconsistent. */
int px_pthread_mutex_consistent(px_pthread_mutex_t *m)
{
    (void)m;
    return EINVAL;
}
