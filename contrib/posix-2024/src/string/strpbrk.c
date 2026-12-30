/* strpbrk - POSIX.1-2024, <string.h> */
#include "px_string.h"

char *px_strpbrk(const char *s, const char *accept)
{
    s += px_strcspn(s, accept);
    return *s != '\0' ? (char *)s : NULL;
}
