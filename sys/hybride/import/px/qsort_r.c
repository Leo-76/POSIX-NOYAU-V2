/* qsort_r - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

static void swap(char *a, char *b, size_t size)
{
    while (size--) {
        char t = *a;

        *a++ = *b;
        *b++ = t;
    }
}

static void sift_down(char *base, size_t root, size_t n, size_t size,
                      int (*cmp)(const void *, const void *, void *), void *arg)
{
    while (root < n / 2) {
        size_t child = 2 * root + 1;

        if (child + 1 < n && cmp(base + child * size, base + (child + 1) * size, arg) < 0)
            child++;
        if (cmp(base + root * size, base + child * size, arg) >= 0)
            return;
        swap(base + root * size, base + child * size, size);
        root = child;
    }
}

/* Heapsort: in place, O(n log n) in the worst case, not stable. */
void px_qsort_r(void *base, size_t n, size_t size,
                int (*cmp)(const void *, const void *, void *), void *arg)
{
    size_t i;

    for (i = n / 2; i-- > 0;)
        sift_down(base, i, n, size, cmp, arg);
    for (i = n; i-- > 1;) {
        swap(base, (char *)base + i * size, size);
        sift_down(base, 0, i, size, cmp, arg);
    }
}
