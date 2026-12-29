/* strrchr - POSIX.1-2024, <string.h> */
#include "px_string.h"

char *px_strrchr(const char *s, int c)
{
    const char *last = NULL;

    do {
        if (*s == (char)c)
            last = s;
    } while (*s++ != '\0');
    return (char *)last;
}
