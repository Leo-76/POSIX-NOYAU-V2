/* l64a - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <stdint.h>

char *px_l64a(long value)
{
    static const char digits[] =
        "./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    static char out[7];
    uint32_t v = (uint32_t)value;
    int i = 0;

    for (; v != 0; v >>= 6)
        out[i++] = digits[v & 63];
    out[i] = '\0';
    return out;
}
