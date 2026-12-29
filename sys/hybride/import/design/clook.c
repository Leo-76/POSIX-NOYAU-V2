/* Ordonnancement de disque C-LOOK, extrait de BSD-KERNEL-DESIGN src/dev.c. */
#include <stdlib.h>
#include "clook.h"
static unsigned start;
static int cmp(const void *a, const void *b) {
    unsigned x = *(const unsigned *)a, y = *(const unsigned *)b;
    int wx = x < start, wy = y < start;     /* behind the head: next sweep */
    if (wx != wy) return wx - wy;
    return (x > y) - (x < y);
}
void clook(unsigned *req, size_t n, unsigned head) {
    start = head;
    qsort(req, n, sizeof *req, cmp);
}
