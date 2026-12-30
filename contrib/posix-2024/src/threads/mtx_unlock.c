/* mtx_unlock - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

int px_mtx_unlock(px_pthread_mutex_t *m)
{
    return px_pthread_mutex_unlock(m) == 0 ? thrd_success : thrd_error;
}
