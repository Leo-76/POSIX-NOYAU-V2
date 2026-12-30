/* wmemmove - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <string.h>

wchar_t *px_wmemmove(wchar_t *dst, const wchar_t *src, size_t n)
{
    return memmove(dst, src, n * sizeof *dst);
}
