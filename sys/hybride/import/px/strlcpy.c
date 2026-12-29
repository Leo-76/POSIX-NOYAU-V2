/* strlcpy - POSIX.1-2024, <string.h> */
#include "px_string.h"

size_t px_strlcpy(char *restrict dst, const char *restrict src, size_t size)
{
    size_t len = px_strlen(src);

    if (size != 0) {
        size_t n = len < size ? len : size - 1;

        px_memcpy(dst, src, n);
        dst[n] = '\0';
    }
    return len;
}
