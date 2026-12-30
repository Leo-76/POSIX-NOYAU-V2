/* thrd_equal - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include <pthread.h>
#include "../../include/px_pthread.h"

int px_thrd_equal(thrd_t a, thrd_t b)
{
    return pthread_equal(a, b);
}
