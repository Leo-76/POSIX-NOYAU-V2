/* wcsxfrm_l - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

size_t px_wcsxfrm_l(wchar_t *restrict dst, const wchar_t *restrict src, size_t n, locale_t loc)
{
    (void)loc;
    return px_wcsxfrm(dst, src, n);
}
