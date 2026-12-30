/* memccpy - POSIX.1-2024, <string.h> */
#include "px_string.h"

void *px_memccpy(void *restrict dst, const void *restrict src, int c, size_t n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;

    while (n--)
        if ((*d++ = *s++) == (unsigned char)c)
            return d;
    return NULL;
}
