/* pthread_rwlock_trywrlock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_rwlock_trywrlock(px_pthread_rwlock_t *l)
{
    int err = 0;

    px_pthread_mutex_lock(&l->lock);
    if (l->writer != 0 || l->active > 0)
        err = EBUSY;
    else
        l->writer = px_thread_id();
    px_pthread_mutex_unlock(&l->lock);
    return err;
}
