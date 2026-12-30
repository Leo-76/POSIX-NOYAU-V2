/* wcsftime - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include "px_time.h"
#include <stdlib.h>

size_t px_wcsftime(wchar_t *restrict s, size_t max, const wchar_t *restrict format,
                   const struct tm *restrict tm)
{
    size_t n = 0, len = 0;
    char *fmt, *out;

    while (format[len] != L'\0')
        if (format[len] < 0 || format[len++] > 255)
            return 0;
    fmt = malloc(len + 1);
    out = malloc(max != 0 ? max : 1);
    if (fmt != NULL && out != NULL) {
        for (size_t i = 0; i <= len; i++)
            fmt[i] = (char)format[i];
        n = px_strftime(out, max, fmt, tm);
        for (size_t i = 0; i < max && (i < n || i == n); i++)
            s[i] = (unsigned char)out[i];
    }
    free(fmt);
    free(out);
    return n;
}
