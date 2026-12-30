/* pthread_condattr_init - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"

int px_pthread_condattr_init(px_pthread_condattr_t *a)
{
    a->clock = CLOCK_REALTIME;
    a->pshared = PTHREAD_PROCESS_PRIVATE;
    return 0;
}
