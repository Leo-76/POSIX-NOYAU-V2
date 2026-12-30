/* wmemchr - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wmemchr(const wchar_t *s, wchar_t c, size_t n)
{
    for (; n--; s++)
        if (*s == c)
            return (wchar_t *)s;
    return NULL;
}
