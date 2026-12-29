/* atoi - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

int px_atoi(const char *s)
{
    return (int)px_strtol(s, NULL, 10);
}
