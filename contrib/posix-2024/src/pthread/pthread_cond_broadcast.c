/* pthread_cond_broadcast - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_cond_broadcast(px_pthread_cond_t *c)
{
    atomic_fetch_add(&c->seq, 1);
    px_futex_wake(&c->seq, INT_MAX);
    return 0;
}
