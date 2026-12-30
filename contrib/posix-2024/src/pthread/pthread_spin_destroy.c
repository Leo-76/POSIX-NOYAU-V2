/* pthread_spin_destroy - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_spin_destroy(px_pthread_spinlock_t *s)
{
    return atomic_load(s) ? EBUSY : 0;
}
