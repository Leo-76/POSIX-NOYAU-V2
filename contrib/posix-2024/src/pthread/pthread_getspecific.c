/* pthread_getspecific - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"
#include "keys.h"

void *px_pthread_getspecific(px_pthread_key_t key)
{
    if (key >= PX_KEYS || px_values[key].generation != px_keys[key].generation || !px_keys[key].used)
        return NULL;
    return px_values[key].value;
}
