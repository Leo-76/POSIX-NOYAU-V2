/* pthread_rwlock_init - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_rwlock_init(px_pthread_rwlock_t *restrict l, const px_pthread_rwlockattr_t *restrict a)
{
    (void)a;
    memset(l, 0, sizeof *l);
    return 0;
}
