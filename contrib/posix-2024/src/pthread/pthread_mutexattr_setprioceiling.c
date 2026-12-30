/* pthread_mutexattr_setprioceiling - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutexattr_setprioceiling(px_pthread_mutexattr_t *a, int value)
{
    a->ceiling = value;
    return 0;
}
