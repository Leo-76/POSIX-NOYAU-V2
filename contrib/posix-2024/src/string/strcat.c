/* strcat - POSIX.1-2024, <string.h> */
#include "px_string.h"

char *px_strcat(char *restrict dst, const char *restrict src)
{
    px_stpcpy(dst + px_strlen(dst), src);
    return dst;
}
