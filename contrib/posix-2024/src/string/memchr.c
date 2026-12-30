/* memchr - POSIX.1-2024, <string.h> */
#include "px_string.h"

void *px_memchr(const void *s, int c, size_t n)
{
    const unsigned char *p = s;

    for (; n--; p++)
        if (*p == (unsigned char)c)
            return (void *)p;
    return NULL;
}
