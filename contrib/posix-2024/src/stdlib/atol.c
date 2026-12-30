/* atol - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

long px_atol(const char *s)
{
    return px_strtol(s, NULL, 10);
}
