/* wcsncat - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wcsncat(wchar_t *restrict dst, const wchar_t *restrict src, size_t n)
{
    wchar_t *end = dst + px_wcslen(dst);
    size_t len = px_wcsnlen(src, n);

    px_wmemcpy(end, src, len);
    end[len] = 0;
    return dst;
}
