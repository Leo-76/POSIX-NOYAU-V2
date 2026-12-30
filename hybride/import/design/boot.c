#include <stdlib.h>
#include "boot.h"
static int cmp(const void *a, const void *b) {
    const struct sysinit *x = a, *y = b;
    if (x->subsystem != y->subsystem) return x->subsystem < y->subsystem ? -1 : 1;
    return (x->order > y->order) - (x->order < y->order);
}
size_t mi_startup(struct sysinit *v, size_t n) {
    qsort(v, n, sizeof *v, cmp);
    size_t i = 0;
    while (i < n && v[i].fn(v[i].arg) == 0) i++;
    return i;
}
