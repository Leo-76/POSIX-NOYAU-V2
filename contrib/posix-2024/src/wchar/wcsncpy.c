/* wcsncpy - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wcsncpy(wchar_t *restrict dst, const wchar_t *restrict src, size_t n)
{
    px_wcpncpy(dst, src, n);
    return dst;
}
