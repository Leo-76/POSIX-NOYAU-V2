/* realloc - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <string.h>
#include "heap.h"

void *px_realloc(void *p, size_t size)
{
    size_t old;
    void *q;

    if (p == NULL)
        return px_malloc(size);
    old = ((struct px_block *)p - 1)->size;
    if (size <= old && size > old / 2)
        return p;
    q = px_malloc(size);
    if (q == NULL)
        return NULL;
    memcpy(q, p, size < old ? size : old);
    px_free(p);
    return q;
}
