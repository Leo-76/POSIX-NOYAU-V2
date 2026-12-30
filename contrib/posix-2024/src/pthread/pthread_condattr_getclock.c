/* pthread_condattr_getclock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_condattr_getclock(const px_pthread_condattr_t *restrict a, clockid_t *restrict value)
{
    *value = a->clock;
    return 0;
}
