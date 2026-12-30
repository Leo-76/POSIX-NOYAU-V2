/* call_once - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include "../../include/px_pthread.h"

void px_call_once(px_pthread_once_t *flag, void (*func)(void))
{
    px_pthread_once(flag, func);
}
