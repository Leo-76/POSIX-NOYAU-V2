/* wmemcpy - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wmemcpy(wchar_t *restrict dst, const wchar_t *restrict src, size_t n)
{
    for (size_t i = 0; i < n; i++)
        dst[i] = src[i];
    return dst;
}
