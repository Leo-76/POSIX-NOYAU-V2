/* tss_set - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

int px_tss_set(px_pthread_key_t key, void *value)
{
    return px_pthread_setspecific(key, value) == 0 ? thrd_success : thrd_error;
}
