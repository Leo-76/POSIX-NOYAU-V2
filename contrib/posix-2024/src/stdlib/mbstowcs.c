/* mbstowcs - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <string.h>

size_t px_mbstowcs(wchar_t *restrict dst, const char *restrict src, size_t n)
{
    size_t i = 0;

    if (dst == NULL)
        return strlen(src);
    for (; i < n; i++)
        if ((dst[i] = (unsigned char)src[i]) == 0)
            break;
    return i;
}
