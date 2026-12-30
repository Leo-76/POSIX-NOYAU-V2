/* pthread_spin_unlock - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_spin_unlock(px_pthread_spinlock_t *s)
{
    atomic_store_explicit(s, 0, memory_order_release);
    return 0;
}
