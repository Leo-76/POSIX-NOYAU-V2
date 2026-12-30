/* atoll - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

long long px_atoll(const char *s)
{
    return px_strtoll(s, NULL, 10);
}
