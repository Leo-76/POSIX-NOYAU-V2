#ifndef PX_HEAP_H
#define PX_HEAP_H

#include <stddef.h>

#define PX_ALIGN ((size_t)16)

/* Header placed just before each payload; its size is a multiple of PX_ALIGN. */
struct px_block {
    size_t size;                          /* payload bytes */
    size_t free;
    struct px_block *prev, *next;         /* neighbours in the same mapping */
    struct px_block *fprev, *fnext;       /* free list */
};

/* The caller must hold the heap lock for the *_locked functions. */
void px_heap_lock(void);
void px_heap_unlock(void);
void *px_alloc_locked(size_t size, size_t align);
void px_free_locked(void *p);

#endif
