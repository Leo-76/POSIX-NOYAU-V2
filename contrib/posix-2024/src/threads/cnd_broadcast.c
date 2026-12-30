/* cnd_broadcast - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

int px_cnd_broadcast(px_pthread_cond_t *c)
{
    return px_pthread_cond_broadcast(c) == 0 ? thrd_success : thrd_error;
}
