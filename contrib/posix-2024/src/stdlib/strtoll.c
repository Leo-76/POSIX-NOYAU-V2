/* strtoll - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <limits.h>
#include "parse.h"

long long px_strtoll(const char *restrict s, char **restrict endp, int base)
{
    const char *end;
    struct px_number n = px_parse(s, &end, base);
    unsigned long long limit = (unsigned long long)LLONG_MAX + n.negative;

    if (endp != NULL)
        *endp = (char *)end;
    if (n.overflow || n.magnitude > limit) {
        errno = ERANGE;
        return n.negative ? LLONG_MIN : LLONG_MAX;
    }
    if (n.negative && n.magnitude != 0)
        return -(long long)(n.magnitude - 1) - 1;
    return (long long)n.magnitude;
}
