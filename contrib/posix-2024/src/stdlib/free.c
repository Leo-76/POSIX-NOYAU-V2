/* free - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "heap.h"

/* Only for pointers returned by the px_ allocation functions. */
void px_free(void *p)
{
    if (p == NULL)
        return;
    px_heap_lock();
    px_free_locked(p);
    px_heap_unlock();
}
