/* strcmp - POSIX.1-2024, <string.h> */
#include "px_string.h"

int px_strcmp(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}
