/* pthread_mutexattr_setprotocol - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutexattr_setprotocol(px_pthread_mutexattr_t *a, int value)
{
    if (!(value == PTHREAD_PRIO_NONE))
        return EINVAL;
    a->protocol = value;
    return 0;
}
