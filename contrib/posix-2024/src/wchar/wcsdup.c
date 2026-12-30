/* wcsdup - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <stdlib.h>

wchar_t *px_wcsdup(const wchar_t *s)
{
    size_t n = px_wcslen(s) + 1;
    wchar_t *copy = malloc(n * sizeof *copy);

    return copy ? px_wmemcpy(copy, s, n) : NULL;
}
