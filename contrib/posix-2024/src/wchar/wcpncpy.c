/* wcpncpy - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wcpncpy(wchar_t *restrict dst, const wchar_t *restrict src, size_t n)
{
    size_t len = px_wcsnlen(src, n);

    px_wmemcpy(dst, src, len);
    px_wmemset(dst + len, 0, n - len);
    return dst + len;
}
