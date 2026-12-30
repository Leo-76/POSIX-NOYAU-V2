/* strtoumax - POSIX.1-2024, <inttypes.h> */
#include "px_inttypes.h"
#include "../../include/px_stdlib.h"

uintmax_t px_strtoumax(const char *restrict s, char **restrict end, int base)
{
    return px_strtoull(s, end, base);
}
