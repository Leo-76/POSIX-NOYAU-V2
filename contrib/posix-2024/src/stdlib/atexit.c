/* atexit - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <stddef.h>
#include <stdlib.h>
#include "atexit.h"

struct px_handlers px_exit_handlers, px_quick_handlers;

int px_handlers_add(struct px_handlers *h, void (*fn)(void))
{
    if (h->count == h->capacity) {
        size_t cap = h->capacity ? h->capacity * 2 : 32;
        void (**grown)(void) = realloc(h->fn, cap * sizeof *grown);

        if (grown == NULL)
            return -1;
        h->fn = grown;
        h->capacity = cap;
    }
    h->fn[h->count++] = fn;
    return 0;
}

/* Last registered runs first, including handlers added while running. */
void px_handlers_run(struct px_handlers *h)
{
    while (h->count > 0)
        h->fn[--h->count]();
}

/* Handlers run only through px_exit, not through the libc exit(). */
int px_atexit(void (*fn)(void))
{
    return px_handlers_add(&px_exit_handlers, fn);
}
