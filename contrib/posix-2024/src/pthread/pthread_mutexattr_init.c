/* pthread_mutexattr_init - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutexattr_init(px_pthread_mutexattr_t *a)
{
    memset(a, 0, sizeof *a);
    a->type = PTHREAD_MUTEX_DEFAULT;
    return 0;
}
