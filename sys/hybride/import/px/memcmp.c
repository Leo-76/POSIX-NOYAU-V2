/* memcmp - POSIX.1-2024, <string.h> */
#include "px_string.h"

int px_memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;

    for (; n--; x++, y++)
        if (*x != *y)
            return *x - *y;
    return 0;
}
