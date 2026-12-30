/* strnlen - POSIX.1-2024, <string.h> */
#include "px_string.h"

size_t px_strnlen(const char *s, size_t max)
{
    size_t n = 0;

    while (n < max && s[n] != '\0')
        n++;
    return n;
}
