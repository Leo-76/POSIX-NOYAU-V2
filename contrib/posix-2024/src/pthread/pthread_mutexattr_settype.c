/* pthread_mutexattr_settype - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutexattr_settype(px_pthread_mutexattr_t *a, int value)
{
    if (!(value == PTHREAD_MUTEX_NORMAL || value == PTHREAD_MUTEX_RECURSIVE || value == PTHREAD_MUTEX_ERRORCHECK || value == PTHREAD_MUTEX_DEFAULT))
        return EINVAL;
    a->type = value;
    return 0;
}
