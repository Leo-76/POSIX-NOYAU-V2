/* strncpy - POSIX.1-2024, <string.h> */
#include "px_string.h"

char *px_strncpy(char *restrict dst, const char *restrict src, size_t n)
{
    px_stpncpy(dst, src, n);
    return dst;
}
