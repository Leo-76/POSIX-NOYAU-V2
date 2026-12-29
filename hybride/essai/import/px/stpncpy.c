/* stpncpy - POSIX.1-2024, <string.h> */
#include "px_string.h"

char *px_stpncpy(char *restrict dst, const char *restrict src, size_t n)
{
    size_t len = px_strnlen(src, n);

    px_memcpy(dst, src, len);
    px_memset(dst + len, 0, n - len);
    return dst + len;
}
