/* wcscasecmp - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <stdint.h>

int px_wcscasecmp(const wchar_t *a, const wchar_t *b)
{
    return px_wcsncasecmp(a, b, SIZE_MAX);
}
