/* pthread_rwlock_destroy - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_rwlock_destroy(px_pthread_rwlock_t *l)
{
    return l->active || l->writer ? EBUSY : 0;
}
