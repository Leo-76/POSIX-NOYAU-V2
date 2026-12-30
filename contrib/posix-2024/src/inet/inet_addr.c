/* inet_addr - POSIX.1-2024, <arpa/inet.h> */
#include "px_inet.h"
#include <stdlib.h>

/* "a", "a.b", "a.b.c" or "a.b.c.d", each part decimal, octal or hexadecimal. */
in_addr_t px_inet_addr(const char *s)
{
    uint32_t part[4];
    int n = 0;

    for (;;) {
        char *end;
        unsigned long v;

        if (*s < '0' || *s > '9')
            return (in_addr_t)-1;
        v = strtoul(s, &end, 0);
        if (v > 0xffffffffUL || end == s)
            return (in_addr_t)-1;
        part[n++] = (uint32_t)v;
        s = end;
        if (*s != '.' || n == 4)
            break;
        s++;
    }
    if (*s != '\0')
        return (in_addr_t)-1;
    for (int i = 0; i < n - 1; i++)
        if (part[i] > 255)
            return (in_addr_t)-1;
    if (n > 1 && part[n - 1] > 0xffffffffu >> (8 * (n - 1)))
        return (in_addr_t)-1;
    uint32_t value = part[n - 1];
    for (int i = 0; i < n - 1; i++)
        value |= part[i] << (24 - 8 * i);
    return px_htonl(value);
}
