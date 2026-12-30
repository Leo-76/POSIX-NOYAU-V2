/* heap - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <sys/mman.h>
#include "heap.h"

_Static_assert(sizeof(struct px_block) % 16 == 0, "header breaks alignment");

#define ARENA ((size_t)1 << 20)

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static struct px_block *free_list;

void px_heap_lock(void) { pthread_mutex_lock(&lock); }
void px_heap_unlock(void) { pthread_mutex_unlock(&lock); }

static void list_add(struct px_block *b)
{
    b->free = 1;
    b->fprev = NULL;
    b->fnext = free_list;
    if (free_list != NULL)
        free_list->fprev = b;
    free_list = b;
}

static void list_remove(struct px_block *b)
{
    b->free = 0;
    if (b->fprev != NULL)
        b->fprev->fnext = b->fnext;
    else
        free_list = b->fnext;
    if (b->fnext != NULL)
        b->fnext->fprev = b->fprev;
}

/* Cuts b after `size` payload bytes and returns the second part, or NULL if too small. */
static struct px_block *split(struct px_block *b, size_t size)
{
    struct px_block *rest;

    if (b->size < size + sizeof *b + PX_ALIGN)
        return NULL;
    rest = (struct px_block *)((char *)(b + 1) + size);
    rest->size = b->size - size - sizeof *b;
    rest->prev = b;
    rest->next = b->next;
    if (b->next != NULL)
        b->next->prev = rest;
    b->next = rest;
    b->size = size;
    return rest;
}

static struct px_block *grow(size_t need)
{
    size_t total = need + sizeof(struct px_block);
    struct px_block *b;

    total = total < ARENA ? ARENA : (total + 4095) & ~(size_t)4095;
    b = mmap(NULL, total, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (b == MAP_FAILED)
        return NULL;
    b->size = total - sizeof *b;
    b->prev = b->next = NULL;
    list_add(b);
    return b;
}

void *px_alloc_locked(size_t size, size_t align)
{
    struct px_block *b, *rest;
    size_t need, slack;

    if (size > SIZE_MAX / 4 || align > SIZE_MAX / 4) {
        errno = ENOMEM;
        return NULL;
    }
    size = size == 0 ? PX_ALIGN : (size + PX_ALIGN - 1) & ~(PX_ALIGN - 1);
    /* room to move the payload forward and leave a valid block behind */
    slack = align > PX_ALIGN ? align + sizeof *b + PX_ALIGN : 0;
    need = size + slack;

    for (b = free_list; b != NULL && b->size < need; b = b->fnext)
        ;
    if (b == NULL && (b = grow(need)) == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    list_remove(b);

    if (align > PX_ALIGN && (uintptr_t)(b + 1) % align != 0) {
        uintptr_t at = (uintptr_t)(b + 1) + sizeof *b + PX_ALIGN;

        at = (at + align - 1) & ~(uintptr_t)(align - 1);
        rest = split(b, at - sizeof *b - (uintptr_t)(b + 1));
        list_add(b);
        b = rest;
        b->free = 0;
    }
    if ((rest = split(b, size)) != NULL)
        list_add(rest);
    return b + 1;
}

/* Merges b->next into b. */
static void merge(struct px_block *b)
{
    struct px_block *n = b->next;

    b->size += sizeof *n + n->size;
    b->next = n->next;
    if (n->next != NULL)
        n->next->prev = b;
}

void px_free_locked(void *p)
{
    struct px_block *b = (struct px_block *)p - 1;

    if (b->next != NULL && b->next->free) {
        list_remove(b->next);
        merge(b);
    }
    if (b->prev != NULL && b->prev->free) {
        b = b->prev;
        list_remove(b);
        merge(b);
    }
    /* give large mappings back to the system once they are empty */
    if (b->prev == NULL && b->next == NULL && b->size + sizeof *b > ARENA)
        munmap(b, b->size + sizeof *b);
    else
        list_add(b);
}
