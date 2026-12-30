/* wcsncasecmp - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <wctype.h>

int px_wcsncasecmp(const wchar_t *a, const wchar_t *b, size_t n)
{
    for (; n--; a++, b++) {
        wint_t x = towlower((wint_t)*a), y = towlower((wint_t)*b);

        if (x != y)
            return x < y ? -1 : 1;
        if (x == 0)
            break;
    }
    return 0;
}
