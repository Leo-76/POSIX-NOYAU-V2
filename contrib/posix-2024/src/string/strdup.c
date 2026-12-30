/* strdup - POSIX.1-2024, <string.h> */
#include "px_string.h"
#include <stdlib.h>

char *px_strdup(const char *s)
{
    size_t n = px_strlen(s) + 1;
    char *copy = malloc(n);

    return copy ? px_memcpy(copy, s, n) : NULL;
}
