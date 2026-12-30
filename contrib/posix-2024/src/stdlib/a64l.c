/* a64l - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <stdint.h>

static int value(char c)
{
    if (c == '.')
        return 0;
    if (c == '/')
        return 1;
    if (c >= '0' && c <= '9')
        return c - '0' + 2;
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 12;
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 38;
    return -1;
}

long px_a64l(const char *s)
{
    uint32_t v = 0;

    for (int i = 0; i < 6 && value(s[i]) >= 0; i++)
        v |= (uint32_t)value(s[i]) << (6 * i);
    return (int32_t)v;
}
