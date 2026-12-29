/* memmem - POSIX.1-2024, <string.h> */
#include "px_string.h"

void *px_memmem(const void *hay, size_t haylen, const void *needle, size_t len)
{
    const unsigned char *h = hay;

    if (len == 0)
        return (void *)hay;
    for (; haylen >= len; h++, haylen--)
        if (px_memcmp(h, needle, len) == 0)
            return (void *)h;
    return NULL;
}
