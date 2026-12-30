/* wcslcat - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

size_t px_wcslcat(wchar_t *restrict dst, const wchar_t *restrict src, size_t size)
{
    size_t used = px_wcsnlen(dst, size);

    if (used == size)
        return size + px_wcslen(src);
    return used + px_wcslcpy(dst + used, src, size - used);
}
