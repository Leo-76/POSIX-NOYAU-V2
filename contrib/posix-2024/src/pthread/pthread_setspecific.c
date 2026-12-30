/* pthread_setspecific - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"
#include "keys.h"

int px_pthread_setspecific(px_pthread_key_t key, const void *value)
{
    if (key >= PX_KEYS || !px_keys[key].used)
        return EINVAL;
    px_values[key].value = (void *)value;
    px_values[key].generation = px_keys[key].generation;
    return px_keys_arm();
}
