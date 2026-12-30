/* strlcat - POSIX.1-2024, <string.h> */
#include "px_string.h"

size_t px_strlcat(char *restrict dst, const char *restrict src, size_t size)
{
    size_t used = px_strnlen(dst, size);

    if (used == size)
        return size + px_strlen(src);
    return used + px_strlcpy(dst + used, src, size - used);
}
