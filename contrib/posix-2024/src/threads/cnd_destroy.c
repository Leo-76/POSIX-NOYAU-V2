/* cnd_destroy - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

void px_cnd_destroy(px_pthread_cond_t *c)
{
    px_pthread_cond_destroy(c);
}
