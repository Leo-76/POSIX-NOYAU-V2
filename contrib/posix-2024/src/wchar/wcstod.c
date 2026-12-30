/* wcstod - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <stdint.h>
#include <stdlib.h>
#include "narrow.h"
#include "../../include/px_stdlib.h"

double px_wcstod(const wchar_t *restrict s, wchar_t **restrict end)
{
    char *copy = px_narrow(s), *stop;
    double v;

    if (end != NULL)
        *end = (wchar_t *)s;
    if (copy == NULL)
        return 0;
    v = px_strtod(copy, &stop);
    if (end != NULL)
        *end = (wchar_t *)s + (stop - copy);
    free(copy);
    return v;
}
