/* wcscspn - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

size_t px_wcscspn(const wchar_t *s, const wchar_t *reject)
{
    size_t n = 0;

    while (s[n] != 0 && px_wcschr(reject, s[n]) == NULL)
        n++;
    return n;
}
