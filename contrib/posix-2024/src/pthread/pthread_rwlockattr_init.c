/* pthread_rwlockattr_init - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_rwlockattr_init(px_pthread_rwlockattr_t *a)
{
    a->pshared = PTHREAD_PROCESS_PRIVATE;
    return 0;
}
