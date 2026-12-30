/* strndup - POSIX.1-2024, <string.h> */
#include "px_string.h"
#include <stdlib.h>

char *px_strndup(const char *s, size_t n)
{
    size_t len = px_strnlen(s, n);
    char *copy = malloc(len + 1);

    if (copy == NULL)
        return NULL;
    px_memcpy(copy, s, len);
    copy[len] = '\0';
    return copy;
}
