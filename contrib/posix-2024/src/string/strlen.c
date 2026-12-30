/* strlen - POSIX.1-2024, <string.h> */
#include "px_string.h"

size_t px_strlen(const char *s)
{
    const char *p = s;

    while (*p != '\0')
        p++;
    return (size_t)(p - s);
}
