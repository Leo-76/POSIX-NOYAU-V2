/* strxfrm - POSIX.1-2024, <string.h> */
#include "px_string.h"

/* C/POSIX locale only: the transformation is the identity. */
size_t px_strxfrm(char *restrict dst, const char *restrict src, size_t n)
{
    size_t len = px_strlen(src);

    if (len < n)
        px_memcpy(dst, src, len + 1);
    return len;
}
