/* strcasecmp - POSIX.1-2024, <strings.h> */
#include "px_strings.h"
#include <stdint.h>

int px_strcasecmp(const char *a, const char *b)
{
    return px_strncasecmp(a, b, SIZE_MAX);
}
