/* mbrtowc - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

size_t px_mbrtowc(wchar_t *restrict out, const char *restrict s, size_t n,
                  mbstate_t *restrict state)
{
    (void)state;
    if (s == NULL)
        return 0;
    if (n == 0)
        return (size_t)-2;
    if (out != NULL)
        *out = (unsigned char)*s;
    return *s != '\0';
}
