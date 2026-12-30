/* thrd_yield - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include <sched.h>
#include "../../include/px_pthread.h"

void px_thrd_yield(void)
{
    sched_yield();
}
