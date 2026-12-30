/* strcoll - POSIX.1-2024, <string.h> */
#include "px_string.h"

/* C/POSIX locale only: collation order is byte order. */
int px_strcoll(const char *a, const char *b)
{
    return px_strcmp(a, b);
}
