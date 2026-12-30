/* strtod - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <float.h>
#include "fparse.h"

double px_strtod(const char *restrict s, char **restrict end)
{
    return (double)px_parse_float(s, end, DBL_MANT_DIG, DBL_MIN_EXP, DBL_MAX_EXP);
}
