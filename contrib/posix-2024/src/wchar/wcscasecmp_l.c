/* wcscasecmp_l - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

int px_wcscasecmp_l(const wchar_t *a, const wchar_t *b, locale_t loc)
{
    (void)loc;
    return px_wcscasecmp(a, b);
}
