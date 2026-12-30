/* parse - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include "parse.h"

static int digit_value(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 10;
    return 36;
}

struct px_number px_parse(const char *s, const char **end, int base)
{
    struct px_number n = {0, 0, 0};
    const char *p = s;
    int d;

    *end = s;
    if (base < 0 || base == 1 || base > 36) {
        errno = EINVAL;
        return n;
    }
    while (isspace((unsigned char)*p))
        p++;
    if (*p == '+' || *p == '-')
        n.negative = *p++ == '-';
    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X')
        && digit_value(p[2]) < 16) {
        p += 2;
        base = 16;
    } else if (base == 0) {
        base = *p == '0' ? 8 : 10;
    }
    for (; (d = digit_value(*p)) < base; p++) {
        if (n.magnitude > (ULLONG_MAX - d) / base)
            n.overflow = 1;
        else
            n.magnitude = n.magnitude * base + d;
        *end = p + 1;
    }
    return n;
}
