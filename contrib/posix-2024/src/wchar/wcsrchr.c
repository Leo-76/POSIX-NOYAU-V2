/* wcsrchr - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wcsrchr(const wchar_t *s, wchar_t c)
{
    const wchar_t *last = NULL;

    do {
        if (*s == c)
            last = s;
    } while (*s++ != 0);
    return (wchar_t *)last;
}
