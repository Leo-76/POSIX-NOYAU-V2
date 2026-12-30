/* wcsncasecmp_l - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

int px_wcsncasecmp_l(const wchar_t *a, const wchar_t *b, size_t n, locale_t loc)
{
    (void)loc;
    return px_wcsncasecmp(a, b, n);
}
