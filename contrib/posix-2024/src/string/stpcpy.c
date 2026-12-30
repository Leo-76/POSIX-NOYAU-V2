/* stpcpy - POSIX.1-2024, <string.h> */
#include "px_string.h"

char *px_stpcpy(char *restrict dst, const char *restrict src)
{
    while ((*dst = *src++) != '\0')
        dst++;
    return dst;
}
