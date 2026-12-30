/* wcsspn - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

size_t px_wcsspn(const wchar_t *s, const wchar_t *accept)
{
    size_t n = 0;

    while (s[n] != 0 && px_wcschr(accept, s[n]) != NULL)
        n++;
    return n;
}
