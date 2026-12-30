/* pthread_rwlock_rdlock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_rwlock_rdlock(px_pthread_rwlock_t *l)
{
    return px_pthread_rwlock_clockrdlock(l, CLOCK_REALTIME, NULL);
}
