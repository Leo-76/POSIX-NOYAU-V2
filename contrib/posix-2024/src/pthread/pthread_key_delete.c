/* pthread_key_delete - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"
#include "keys.h"

int px_pthread_key_delete(px_pthread_key_t key)
{
    int err = EINVAL;

    pthread_mutex_lock(&px_keys_lock);
    if (key < PX_KEYS && px_keys[key].used) {
        px_keys[key].used = 0;
        err = 0;
    }
    pthread_mutex_unlock(&px_keys_lock);
    return err;
}
