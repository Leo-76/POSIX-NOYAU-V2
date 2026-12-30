/* wcpcpy - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wcpcpy(wchar_t *restrict dst, const wchar_t *restrict src)
{
    while ((*dst = *src++) != 0)
        dst++;
    return dst;
}
