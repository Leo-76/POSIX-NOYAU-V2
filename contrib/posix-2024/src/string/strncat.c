/* strncat - POSIX.1-2024, <string.h> */
#include "px_string.h"

char *px_strncat(char *restrict dst, const char *restrict src, size_t n)
{
    char *end = dst + px_strlen(dst);
    size_t len = px_strnlen(src, n);

    px_memcpy(end, src, len);
    end[len] = '\0';
    return dst;
}
