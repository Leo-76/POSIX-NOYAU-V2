/* pthread_key_create - POSIX.1-2024, <pthread.h> */
#include "px_pthread.h"
#include <pthread.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "futex.h"
#include "keys.h"

int px_pthread_key_create(px_pthread_key_t *key, void (*destructor)(void *))
{
    int err = EAGAIN;

    pthread_mutex_lock(&px_keys_lock);
    for (unsigned i = 0; i < PX_KEYS; i++)
        if (!px_keys[i].used) {
            px_keys[i].used = 1;
            px_keys[i].generation++;
            px_keys[i].destructor = destructor;
            *key = i;
            err = 0;
            break;
        }
    pthread_mutex_unlock(&px_keys_lock);
    return err;
}
