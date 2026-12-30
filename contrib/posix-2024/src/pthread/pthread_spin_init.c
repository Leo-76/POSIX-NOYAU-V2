/* pthread_spin_init - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_spin_init(px_pthread_spinlock_t *s, int pshared)
{
    (void)pshared;
    atomic_init(s, 0);
    return 0;
}
