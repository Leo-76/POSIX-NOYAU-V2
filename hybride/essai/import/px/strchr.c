/* strchr - POSIX.1-2024, <string.h> */
#include "px_string.h"

char *px_strchr(const char *s, int c)
{
    for (;; s++) {
        if (*s == (char)c)
            return (char *)s;
        if (*s == '\0')
            return NULL;
    }
}
