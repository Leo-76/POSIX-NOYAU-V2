/* strspn - POSIX.1-2024, <string.h> */
#include "px_string.h"

size_t px_strspn(const char *s, const char *accept)
{
    size_t n = 0;

    while (s[n] != '\0' && px_strchr(accept, s[n]) != NULL)
        n++;
    return n;
}
