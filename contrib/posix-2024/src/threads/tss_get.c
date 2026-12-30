/* tss_get - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

void * px_tss_get(px_pthread_key_t key)
{
    return px_pthread_getspecific(key);
}
