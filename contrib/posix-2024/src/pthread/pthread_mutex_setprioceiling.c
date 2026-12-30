/* pthread_mutex_setprioceiling - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutex_setprioceiling(px_pthread_mutex_t *restrict m, int ceiling, int *restrict old)
{
    int err = px_pthread_mutex_lock(m);

    if (err != 0)
        return err;
    if (old != NULL)
        *old = m->ceiling;
    m->ceiling = ceiling;
    return px_pthread_mutex_unlock(m);
}
