/* pthread_mutex_unlock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutex_unlock(px_pthread_mutex_t *m)
{
    if (m->type != PTHREAD_MUTEX_NORMAL) {
        if (atomic_load(&m->state) == 0 || m->owner != px_thread_id())
            return EPERM;
        if (--m->count > 0)
            return 0;
        m->owner = 0;
    }
    if (atomic_exchange(&m->state, 0) == 2)
        px_futex_wake(&m->state, 1);
    return 0;
}
