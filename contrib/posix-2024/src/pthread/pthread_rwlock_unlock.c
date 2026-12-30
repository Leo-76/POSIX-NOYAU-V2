/* pthread_rwlock_unlock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_rwlock_unlock(px_pthread_rwlock_t *l)
{
    int err = 0;

    px_pthread_mutex_lock(&l->lock);
    if (l->writer == px_thread_id())
        l->writer = 0;
    else if (l->active > 0)
        l->active--;
    else
        err = EPERM;
    if (err == 0 && l->active == 0 && l->writer == 0) {
        px_pthread_cond_broadcast(&l->readers);
        if (l->waiting_writers > 0)
            px_pthread_cond_signal(&l->writers);
    }
    px_pthread_mutex_unlock(&l->lock);
    return err;
}
