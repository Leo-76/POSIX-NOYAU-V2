/* atof - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <stddef.h>

double px_atof(const char *s)
{
    return px_strtod(s, NULL);
}
