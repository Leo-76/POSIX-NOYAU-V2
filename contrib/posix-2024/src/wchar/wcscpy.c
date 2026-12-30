/* wcscpy - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wcscpy(wchar_t *restrict dst, const wchar_t *restrict src)
{
    px_wcpcpy(dst, src);
    return dst;
}
