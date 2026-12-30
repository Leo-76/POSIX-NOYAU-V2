/* mblen - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

int px_mblen(const char *s, size_t n)
{
    return px_mbtowc(NULL, s, n);
}
