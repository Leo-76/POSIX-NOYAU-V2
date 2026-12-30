/* Thread-specific data. One libc key provides the thread-exit hook. */
#include <stddef.h>
#include "keys.h"

#define PTHREAD_DESTRUCTOR_ITERATIONS_PX 4

struct px_key px_keys[PX_KEYS];
pthread_mutex_t px_keys_lock = PTHREAD_MUTEX_INITIALIZER;
_Thread_local struct px_value px_values[PX_KEYS];

static pthread_key_t hook;
static pthread_once_t hook_once = PTHREAD_ONCE_INIT;
static int hook_error;

static void run_destructors(void *unused)
{
    (void)unused;
    for (int round = 0; round < PTHREAD_DESTRUCTOR_ITERATIONS_PX; round++) {
        int again = 0;

        for (unsigned i = 0; i < PX_KEYS; i++) {
            void *value = px_values[i].value;

            if (value != NULL && px_keys[i].used && px_values[i].generation == px_keys[i].generation
                && px_keys[i].destructor != NULL) {
                px_values[i].value = NULL;
                px_keys[i].destructor(value);
                again = 1;
            }
        }
        if (!again)
            break;
    }
}

static void create_hook(void)
{
    hook_error = pthread_key_create(&hook, run_destructors);
}

int px_keys_arm(void)
{
    pthread_once(&hook_once, create_hook);
    return hook_error ? hook_error : pthread_setspecific(hook, px_values);
}
