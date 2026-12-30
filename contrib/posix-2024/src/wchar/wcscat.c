/* wcscat - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wcscat(wchar_t *restrict dst, const wchar_t *restrict src)
{
    px_wcpcpy(dst + px_wcslen(dst), src);
    return dst;
}
