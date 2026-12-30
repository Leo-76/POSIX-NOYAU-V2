/* wcslen - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

size_t px_wcslen(const wchar_t *s)
{
    const wchar_t *p = s;

    while (*p != 0)
        p++;
    return (size_t)(p - s);
}
