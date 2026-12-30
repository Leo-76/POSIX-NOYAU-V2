/* wcstoull - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <stdint.h>
#include <stdlib.h>
#include "narrow.h"
#include "../../include/px_stdlib.h"

unsigned long long px_wcstoull(const wchar_t *restrict s, wchar_t **restrict end, int base)
{
    char *copy = px_narrow(s), *stop;
    unsigned long long v;

    if (end != NULL)
        *end = (wchar_t *)s;
    if (copy == NULL)
        return 0;
    v = px_strtoull(copy, &stop, base);
    if (end != NULL)
        *end = (wchar_t *)s + (stop - copy);
    free(copy);
    return v;
}
