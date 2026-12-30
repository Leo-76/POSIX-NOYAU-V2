/* strtok - POSIX.1-2024, <string.h> */
#include "px_string.h"

/* Not thread-safe, as permitted by POSIX. */
char *px_strtok(char *restrict s, const char *restrict sep)
{
    static char *state;

    return px_strtok_r(s, sep, &state);
}
