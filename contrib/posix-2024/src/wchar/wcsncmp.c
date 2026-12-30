/* wcsncmp - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

int px_wcsncmp(const wchar_t *a, const wchar_t *b, size_t n)
{
    for (; n--; a++, b++) {
        if (*a != *b)
            return *a < *b ? -1 : 1;
        if (*a == 0)
            break;
    }
    return 0;
}
