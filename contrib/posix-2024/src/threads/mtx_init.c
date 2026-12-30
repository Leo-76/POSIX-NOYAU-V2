/* mtx_init - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

int px_mtx_init(px_pthread_mutex_t *m, int type)
{
    px_pthread_mutexattr_t a;

    px_pthread_mutexattr_init(&a);
    a.type = (type & mtx_recursive) ? PTHREAD_MUTEX_RECURSIVE : PTHREAD_MUTEX_NORMAL;
    px_pthread_mutex_init(m, &a);
    return thrd_success;
}
