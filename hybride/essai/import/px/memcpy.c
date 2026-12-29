/* memcpy - POSIX.1-2024, <string.h> */
#include "px_string.h"

void *px_memcpy(void *restrict dst, const void *restrict src, size_t n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;

    while (n--)
        *d++ = *s++;
    return dst;
}
