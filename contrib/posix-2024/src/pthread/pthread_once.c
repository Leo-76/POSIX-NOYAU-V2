/* pthread_once - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

/* 0: not run, 1: running, 2: done. */
int px_pthread_once(px_pthread_once_t *once, void (*init)(void))
{
    int state = atomic_load(once);

    while (state != 2) {
        int expected = 0;

        if (atomic_compare_exchange_strong(once, &expected, 1)) {
            init();
            atomic_store(once, 2);
            px_futex_wake(once, INT_MAX);
        } else if (expected == 1) {
            px_futex_wait(once, 1, CLOCK_REALTIME, NULL);
        }
        state = atomic_load(once);
    }
    return 0;
}
