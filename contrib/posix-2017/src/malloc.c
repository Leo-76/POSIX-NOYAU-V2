/* Allocator: power-of-two size classes with free lists for blocks up to 64 KiB, direct mmap above.
 * One global lock, held across fork so that the child never inherits it locked. */
#include <pthread.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#define MINSHIFT 5                        /* 32-byte blocks */
#define MAXSHIFT 16
#define ARENA (1UL << 20)
typedef struct Head { size_t size; uintptr_t base; } Head;      /* 16 bytes before each pointer */
typedef struct Free { struct Free *next; } Free;
static Free *lists[MAXSHIFT + 1];
static char *arena, *arena_end;
static int lock;
static void acquire(void) { while (__atomic_exchange_n(&lock, 1, __ATOMIC_ACQUIRE)) __builtin_ia32_pause(); }
static void release(void) { __atomic_store_n(&lock, 0, __ATOMIC_RELEASE); }
__attribute__((constructor)) static void fork_safety(void) { pthread_atfork(acquire, release, release); }

static void *pages(size_t n) {
    void *p = mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return p == MAP_FAILED ? NULL : p;
}
static int shift_for(size_t total) { int s = MINSHIFT; while (((size_t)1 << s) < total) s++; return s; }

void *malloc(size_t n) {
    if (n > PTRDIFF_MAX - 4096) { errno = ENOMEM; return NULL; }
    size_t total = n + sizeof(Head);
    Head *h;
    if (total > (1UL << MAXSHIFT)) {
        total = (total + 4095) & ~(size_t)4095;
        if (!(h = pages(total))) { errno = ENOMEM; return NULL; }
        h->size = total; h->base = (uintptr_t)h;
        return h + 1;
    }
    int s = shift_for(total);
    size_t block = (size_t)1 << s;
    acquire();
    if (lists[s]) {
        h = (Head *)(void *)lists[s] - 1;
        lists[s] = lists[s]->next;
    } else {
        if ((size_t)(arena_end - arena) < block) {
            char *a = pages(ARENA);
            if (!a) { release(); errno = ENOMEM; return NULL; }
            arena = a; arena_end = a + ARENA;
        }
        h = (Head *)(void *)arena;
        arena += block;
    }
    release();
    h->size = block; h->base = (uintptr_t)h;
    return h + 1;
}
void free(void *p) {
    if (!p) return;
    Head *h = (Head *)p - 1;
    if (h->size == 0) {                     /* aligned pointer: header points at the real block */
        p = (void *)h->base; h = (Head *)p - 1;
    }
    if (h->size > (1UL << MAXSHIFT)) { int e = errno; munmap(h, h->size); errno = e; return; }
    int s = shift_for(h->size);
    acquire();
    ((Free *)p)->next = lists[s]; lists[s] = p;
    release();
}
static size_t usable(void *p) {
    Head *h = (Head *)p - 1;
    if (h->size) return h->size - sizeof(Head);
    char *base = (void *)h->base;
    return usable(base) - (size_t)((char *)p - base);
}
void *calloc(size_t a, size_t b) {
    size_t n;
    if (__builtin_mul_overflow(a, b, &n)) { errno = ENOMEM; return NULL; }
    void *p = malloc(n);
    if (p) memset(p, 0, n);
    return p;
}
void *realloc(void *p, size_t n) {
    if (!p) return malloc(n);
    size_t have = usable(p);
    if (n <= have && n >= have / 4) return p;
    void *q = malloc(n);
    if (!q) return NULL;
    memcpy(q, p, have < n ? have : n);
    free(p);
    return q;
}
static void *aligned(size_t al, size_t n) {
    if (al <= 16) return malloc(n);
    if (n > SIZE_MAX - al - 16) return NULL;
    char *raw = malloc(n + al + 16);
    if (!raw) return NULL;
    uintptr_t a = ((uintptr_t)raw + 16 + al - 1) & ~(al - 1);
    Head *h = (Head *)a - 1;
    h->size = 0; h->base = (uintptr_t)raw;
    return (void *)a;
}
int posix_memalign(void **out, size_t al, size_t n) {
    if (al < sizeof(void *) || (al & (al - 1))) return EINVAL;
    int saved = errno;
    void *p = aligned(al, n);
    errno = saved;
    if (!p) return ENOMEM;
    *out = p;
    return 0;
}
/* ISO C / GNU entry points must come from the same allocator */
void *aligned_alloc(size_t al, size_t n) { if (!al || (al & (al - 1))) { errno = EINVAL; return NULL; } return aligned(al, n); }
void *memalign(size_t al, size_t n) { return aligned_alloc(al, n); }
void *valloc(size_t n) { return aligned(4096, n); }
size_t malloc_usable_size(void *p) { return p ? usable(p) : 0; }
