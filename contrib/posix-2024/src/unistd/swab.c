/* swab - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/types.h>

void px_swab(const void *restrict src, void *restrict dst, ssize_t n)
{
    const unsigned char *s = src;
    unsigned char *d = dst;

    for (ssize_t i = 0; i + 1 < n; i += 2) {
        d[i] = s[i + 1];
        d[i + 1] = s[i];
    }
}
