/* pthread_barrierattr_setpshared - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_barrierattr_setpshared(px_pthread_barrierattr_t *a, int value)
{
    if (!(value == PTHREAD_PROCESS_PRIVATE || value == PTHREAD_PROCESS_SHARED))
        return EINVAL;
    a->pshared = value;
    return 0;
}
