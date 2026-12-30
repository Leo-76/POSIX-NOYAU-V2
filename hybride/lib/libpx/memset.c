/* memset - POSIX.1-2024, <string.h> */
#include "px_string.h"

void *px_memset(void *s, int c, size_t n)
{
    unsigned char *p = s;

    while (n--)
        *p++ = (unsigned char)c;
    return s;
}
