/* strtold - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <float.h>
#include "fparse.h"

long double px_strtold(const char *restrict s, char **restrict end)
{
    return (long double)px_parse_float(s, end, LDBL_MANT_DIG, LDBL_MIN_EXP, LDBL_MAX_EXP);
}
