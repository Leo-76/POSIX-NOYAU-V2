/* tss_create - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

int px_tss_create(px_pthread_key_t *key, tss_dtor_t destructor)
{
    return px_pthread_key_create(key, destructor) == 0 ? thrd_success : thrd_error;
}
