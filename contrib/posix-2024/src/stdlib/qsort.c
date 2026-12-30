/* qsort - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

struct wrapper {
    int (*cmp)(const void *, const void *);
};

static int call(const void *a, const void *b, void *arg)
{
    return ((struct wrapper *)arg)->cmp(a, b);
}

void px_qsort(void *base, size_t n, size_t size,
              int (*cmp)(const void *, const void *))
{
    struct wrapper w = {cmp};

    px_qsort_r(base, n, size, call, &w);
}
