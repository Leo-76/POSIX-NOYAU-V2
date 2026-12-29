/* Pages physiques : allocateur buddy (import/design/buddy, BSD-KERNEL-DESIGN).
 * Tas du noyau : puissances de deux (import/bsd43/allocateur, BSD43-Mecanismes). */
#include "mem.h"
#include "../import/design/buddy.h"
#include "../import/bsd43/allocateur.h"

#define DEBUT_PAGES 0x1000000ull         /* 16 Mio */
static struct buddy buddy;
static struct alloc tas;
static int libres = BD_PAGES;

void mem_init(void) { buddy_init(&buddy); a_init(&tas); }

void *page_alloue(void)
{
    int p = buddy_alloc(&buddy, 0);
    if (p < 0) return NULL;
    libres--;
    void *a = (void *)(DEBUT_PAGES + (uint64_t)p * PAGE);
    memset(a, 0, PAGE);
    return a;
}
void page_libere(void *a)
{
    if (buddy_free(&buddy, (int)(((uint64_t)a - DEBUT_PAGES) / PAGE))) panique("page_libere %p", a);
    libres++;
}
int pages_libres(void) { return libres; }

void *malloc(size_t n) { return a_alloue(&tas, n ? n : 1); }
void *calloc(size_t a, size_t b)
{
    if (b && a > (size_t)-1 / b) return NULL;
    void *p = malloc(a * b);
    if (p) memset(p, 0, a * b);
    return p;
}
void free(void *p) { if (p && a_libere(&tas, p)) panique("free %p", p); }
void *realloc(void *p, size_t n)
{
    if (!p) return malloc(n);
    size_t ancien = a_taille(&tas, p);
    if (n <= ancien) return p;
    void *q = malloc(n);
    if (q) { memcpy(q, p, ancien); free(p); }
    return q;
}
