/* wcsxfrm - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

/* C/POSIX locale only: the transformation is the identity. */
size_t px_wcsxfrm(wchar_t *restrict dst, const wchar_t *restrict src, size_t n)
{
    size_t len = px_wcslen(src);

    if (len < n)
        px_wmemcpy(dst, src, len + 1);
    return len;
}
