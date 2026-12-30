/* pthread_mutex_getprioceiling - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_mutex_getprioceiling(const px_pthread_mutex_t *restrict m, int *restrict ceiling)
{
    *ceiling = m->ceiling;
    return 0;
}
