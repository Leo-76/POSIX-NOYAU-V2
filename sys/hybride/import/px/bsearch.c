/* bsearch - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

void *px_bsearch(const void *key, const void *base, size_t n, size_t size,
                 int (*cmp)(const void *, const void *))
{
    const char *first = base;

    while (n > 0) {
        const char *mid = first + (n / 2) * size;
        int r = cmp(key, mid);

        if (r == 0)
            return (void *)mid;
        if (r > 0) {
            first = mid + size;
            n -= n / 2 + 1;
        } else {
            n /= 2;
        }
    }
    return NULL;
}
