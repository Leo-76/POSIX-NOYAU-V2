/* wcsstr - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wcsstr(const wchar_t *restrict hay, const wchar_t *restrict needle)
{
    size_t len = px_wcslen(needle);

    if (len == 0)
        return (wchar_t *)hay;
    for (; *hay != 0; hay++)
        if (px_wcsncmp(hay, needle, len) == 0)
            return (wchar_t *)hay;
    return NULL;
}
