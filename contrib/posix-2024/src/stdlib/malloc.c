/* malloc - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "heap.h"

void *px_malloc(size_t size)
{
    void *p;

    px_heap_lock();
    p = px_alloc_locked(size, PX_ALIGN);
    px_heap_unlock();
    return p;
}
