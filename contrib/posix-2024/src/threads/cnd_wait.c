/* cnd_wait - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

int px_cnd_wait(px_pthread_cond_t *c, px_pthread_mutex_t *m)
{
    return px_pthread_cond_wait(c, m) == 0 ? thrd_success : thrd_error;
}
