/* pthread_spin_lock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include <sched.h>
#include "futex.h"

int px_pthread_spin_lock(px_pthread_spinlock_t *s)
{
    while (atomic_exchange_explicit(s, 1, memory_order_acquire))
        while (atomic_load_explicit(s, memory_order_relaxed))
            sched_yield();
    return 0;
}
