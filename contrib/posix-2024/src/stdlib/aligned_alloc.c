/* aligned_alloc - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include "heap.h"

void *px_aligned_alloc(size_t align, size_t size)
{
    void *p;

    if (align == 0 || (align & (align - 1)) != 0) {
        errno = EINVAL;
        return NULL;
    }
    px_heap_lock();
    p = px_alloc_locked(size, align);
    px_heap_unlock();
    return p;
}
