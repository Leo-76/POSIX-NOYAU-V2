/* cnd_init - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

int px_cnd_init(px_pthread_cond_t *c)
{
    px_pthread_cond_init(c, NULL);
    return thrd_success;
}
