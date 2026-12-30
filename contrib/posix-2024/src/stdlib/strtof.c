/* strtof - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <float.h>
#include "fparse.h"

float px_strtof(const char *restrict s, char **restrict end)
{
    return (float)px_parse_float(s, end, FLT_MANT_DIG, FLT_MIN_EXP, FLT_MAX_EXP);
}
