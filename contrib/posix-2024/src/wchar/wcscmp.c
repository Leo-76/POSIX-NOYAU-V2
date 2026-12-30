/* wcscmp - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <stdint.h>

int px_wcscmp(const wchar_t *a, const wchar_t *b)
{
    return px_wcsncmp(a, b, SIZE_MAX);
}
