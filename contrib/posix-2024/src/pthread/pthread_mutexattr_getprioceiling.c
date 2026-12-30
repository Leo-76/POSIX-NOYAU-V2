/* pthread_mutexattr_getprioceiling - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutexattr_getprioceiling(const px_pthread_mutexattr_t *restrict a, int *restrict value)
{
    *value = a->ceiling;
    return 0;
}
