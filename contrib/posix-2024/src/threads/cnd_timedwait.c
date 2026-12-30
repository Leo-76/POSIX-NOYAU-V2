/* cnd_timedwait - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

int px_cnd_timedwait(px_pthread_cond_t *restrict c, px_pthread_mutex_t *restrict m, const struct timespec *restrict deadline)
{
    int err = px_pthread_cond_timedwait(c, m, deadline);

    return err == 0 ? thrd_success : err == ETIMEDOUT ? thrd_timedout : thrd_error;
}
