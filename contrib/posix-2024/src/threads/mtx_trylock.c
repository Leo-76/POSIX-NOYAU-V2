/* mtx_trylock - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

int px_mtx_trylock(px_pthread_mutex_t *m)
{
    int err = px_pthread_mutex_trylock(m);

    return err == 0 ? thrd_success : err == EBUSY ? thrd_busy : thrd_error;
}
