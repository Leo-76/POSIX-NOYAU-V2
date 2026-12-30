/* thrd_current - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include <pthread.h>
#include "../../include/px_pthread.h"

thrd_t px_thrd_current(void)
{
    return pthread_self();
}
