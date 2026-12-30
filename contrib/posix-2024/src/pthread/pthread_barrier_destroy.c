/* pthread_barrier_destroy - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

/* Waits for released threads to leave before the barrier can be reused. */
int px_pthread_barrier_destroy(px_pthread_barrier_t *b)
{
    px_pthread_mutex_lock(&b->lock);
    if (b->arrived != 0) {
        px_pthread_mutex_unlock(&b->lock);
        return EBUSY;
    }
    while (b->leaving != 0)
        px_pthread_cond_wait(&b->changed, &b->lock);
    px_pthread_mutex_unlock(&b->lock);
    return 0;
}
