/* strncmp - POSIX.1-2024, <string.h> */
#include "px_string.h"

int px_strncmp(const char *a, const char *b, size_t n)
{
    for (; n--; a++, b++)
        if (*a != *b || *a == '\0')
            return (unsigned char)*a - (unsigned char)*b;
    return 0;
}
