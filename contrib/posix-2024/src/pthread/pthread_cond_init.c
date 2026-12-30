/* pthread_cond_init - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_cond_init(px_pthread_cond_t *restrict c, const px_pthread_condattr_t *restrict a)
{
    atomic_init(&c->seq, 0);
    c->clock = a != NULL ? a->clock : CLOCK_REALTIME;
    return 0;
}
