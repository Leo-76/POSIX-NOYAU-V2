/* wcslcpy - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

size_t px_wcslcpy(wchar_t *restrict dst, const wchar_t *restrict src, size_t size)
{
    size_t len = px_wcslen(src);

    if (size != 0) {
        size_t n = len < size ? len : size - 1;

        px_wmemcpy(dst, src, n);
        dst[n] = 0;
    }
    return len;
}
