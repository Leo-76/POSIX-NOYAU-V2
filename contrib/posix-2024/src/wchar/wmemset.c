/* wmemset - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wmemset(wchar_t *s, wchar_t c, size_t n)
{
    for (size_t i = 0; i < n; i++)
        s[i] = c;
    return s;
}
