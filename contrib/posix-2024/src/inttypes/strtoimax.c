/* strtoimax - POSIX.1-2024, <inttypes.h> */
#include "px_inttypes.h"
#include "../../include/px_stdlib.h"

intmax_t px_strtoimax(const char *restrict s, char **restrict end, int base)
{
    return px_strtoll(s, end, base);
}
