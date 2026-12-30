/* wcsnlen - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

size_t px_wcsnlen(const wchar_t *s, size_t max)
{
    size_t n = 0;

    while (n < max && s[n] != 0)
        n++;
    return n;
}
