/* pthread_spin_trylock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_spin_trylock(px_pthread_spinlock_t *s)
{
    return atomic_exchange_explicit(s, 1, memory_order_acquire) ? EBUSY : 0;
}
