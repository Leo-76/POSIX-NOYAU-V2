/* pthread_mutex_destroy - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutex_destroy(px_pthread_mutex_t *m)
{
    return atomic_load(&m->state) != 0 ? EBUSY : 0;
}
