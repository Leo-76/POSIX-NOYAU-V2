/* strcspn - POSIX.1-2024, <string.h> */
#include "px_string.h"

size_t px_strcspn(const char *s, const char *reject)
{
    size_t n = 0;

    while (s[n] != '\0' && px_strchr(reject, s[n]) == NULL)
        n++;
    return n;
}
