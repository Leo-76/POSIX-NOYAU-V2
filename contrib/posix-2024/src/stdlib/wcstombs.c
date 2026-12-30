/* wcstombs - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>

size_t px_wcstombs(char *restrict dst, const wchar_t *restrict src, size_t n)
{
    size_t i = 0;

    for (; dst == NULL || i < n; i++) {
        if (src[i] < 0 || src[i] > 255) {
            errno = EILSEQ;
            return (size_t)-1;
        }
        if (dst != NULL)
            dst[i] = (char)src[i];
        if (src[i] == 0)
            break;
    }
    return i;
}
