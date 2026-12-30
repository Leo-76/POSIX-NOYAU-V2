/* narrow - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <stdlib.h>
#include "narrow.h"

char *px_narrow(const wchar_t *s)
{
    size_t n = 0;
    char *out;

    while (s[n] > 0 && s[n] < 128)
        n++;
    out = malloc(n + 1);
    if (out == NULL)
        return NULL;
    for (size_t i = 0; i < n; i++)
        out[i] = (char)s[i];
    out[n] = '\0';
    return out;
}
