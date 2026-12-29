/* strcpy - POSIX.1-2024, <string.h> */
#include "px_string.h"

char *px_strcpy(char *restrict dst, const char *restrict src)
{
    px_stpcpy(dst, src);
    return dst;
}
