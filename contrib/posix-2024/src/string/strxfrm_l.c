/* strxfrm_l - POSIX.1-2024, <string.h> */
#include "px_string.h"

size_t px_strxfrm_l(char *restrict dst, const char *restrict src, size_t n, locale_t loc)
{
    (void)loc;
    return px_strxfrm(dst, src, n);
}
