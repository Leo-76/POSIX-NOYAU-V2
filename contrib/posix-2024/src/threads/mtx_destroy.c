/* mtx_destroy - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

void px_mtx_destroy(px_pthread_mutex_t *m)
{
    px_pthread_mutex_destroy(m);
}
