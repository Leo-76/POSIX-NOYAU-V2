/* pthread_barrier_wait - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_barrier_wait(px_pthread_barrier_t *b)
{
    int result = 0;

    px_pthread_mutex_lock(&b->lock);
    if (++b->arrived == b->needed) {
        b->leaving += b->needed - 1;
        b->arrived = 0;
        b->generation++;
        px_pthread_cond_broadcast(&b->changed);
        result = PTHREAD_BARRIER_SERIAL_THREAD;
    } else {
        unsigned generation = b->generation;

        while (generation == b->generation)
            px_pthread_cond_wait(&b->changed, &b->lock);
        if (--b->leaving == 0)
            px_pthread_cond_broadcast(&b->changed);
    }
    px_pthread_mutex_unlock(&b->lock);
    return result;
}
