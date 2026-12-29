#include <string.h>
#include "allocateur.h"
void a_init(struct alloc *a) { memset(a, 0, sizeof *a); }
static int pages(struct alloc *a, int n)
{
    for (int i = 0, s = 0; i < ANPAGES; i++) {
        s = a->classe[i] ? 0 : s + 1;
        if (s == n) return i - n + 1;
    }
    return -1;
}
void *a_alloue(struct alloc *a, size_t n)
{
    if (!n || n > (size_t)ANPAGES * APAGE) return 0;
    if (n > APAGE / 2) {                         /* grand : des pages entieres */
        int k = (n + APAGE - 1) / APAGE, p = pages(a, k);
        if (p < 0) return 0;
        for (int i = 0; i < k; i++) a->classe[p + i] = -1;
        a->suite[p] = k;
        return a->zone + p * APAGE;
    }
    int c = 4; while ((size_t)1 << c < n) c++;
    if (!a->libres[c]) {                         /* une page decoupee en morceaux egaux */
        int p = pages(a, 1);
        if (p < 0) return 0;
        a->classe[p] = c;
        for (int d = APAGE - (1 << c); d >= 0; d -= 1 << c) { void *m = a->zone + p * APAGE + d; memcpy(m, &a->libres[c], sizeof m); a->libres[c] = m; }
    }
    void *m = a->libres[c]; memcpy(&a->libres[c], m, sizeof m);
    return m;
}
int a_libere(struct alloc *a, void *ptr)
{
    unsigned char *q = ptr;
    if (q < a->zone || q >= a->zone + sizeof a->zone) return -1;
    int d = q - a->zone, p = d / APAGE, c = a->classe[p];
    if (c > 0) {
        if (d % (1 << c)) return -1;
        memcpy(q, &a->libres[c], sizeof ptr); a->libres[c] = q;
        return 0;
    }
    int k = a->suite[p];
    if (c != -1 || !k || d % APAGE) return -1;
    for (int i = 0; i < k; i++) a->classe[p + i] = 0;
    a->suite[p] = 0;
    return 0;
}
/* NOYAU-ESSAI : ajout pour realloc */
size_t a_taille(struct alloc *a, const void *ptr)
{
    int p = ((const unsigned char *)ptr - a->zone) / APAGE, c = a->classe[p];
    return c > 0 ? (size_t)1 << c : (size_t)a->suite[p] * APAGE;
}
