/* thrd_exit - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include <pthread.h>
#include <stdint.h>
#include "../../include/px_pthread.h"

_Noreturn void px_thrd_exit(int result)
{
    pthread_exit((void *)(intptr_t)result);
}
