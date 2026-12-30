/* thrd_create - POSIX.1-2024, <threads.h> */
#include "px_threads.h"
#include <threads.h>
#include <errno.h>
#include <stddef.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include "../../include/px_pthread.h"

/* Thread creation itself is the libc's pthread_create: see README. */
struct start {
    thrd_start_t func;
    void *arg;
};

static void *trampoline(void *p)
{
    struct start s = *(struct start *)p;

    free(p);
    return (void *)(intptr_t)s.func(s.arg);
}

int px_thrd_create(thrd_t *thread, thrd_start_t func, void *arg)
{
    struct start *s = malloc(sizeof *s);
    int err;

    if (s == NULL)
        return thrd_nomem;
    s->func = func;
    s->arg = arg;
    err = pthread_create(thread, NULL, trampoline, s);
    if (err == 0)
        return thrd_success;
    free(s);
    return err == ENOMEM || err == EAGAIN ? thrd_nomem : thrd_error;
}
