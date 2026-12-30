/* pthread_mutex_trylock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutex_trylock(px_pthread_mutex_t *m)
{
    int expected = 0;

    if (m->type == PTHREAD_MUTEX_RECURSIVE && atomic_load(&m->state) != 0 && m->owner == px_thread_id())
        return px_pthread_mutex_lock(m);
    if (!atomic_compare_exchange_strong(&m->state, &expected, 1))
        return EBUSY;
    if (m->type != PTHREAD_MUTEX_NORMAL) {
        m->owner = px_thread_id();
        m->count = 1;
    }
    return 0;
}
