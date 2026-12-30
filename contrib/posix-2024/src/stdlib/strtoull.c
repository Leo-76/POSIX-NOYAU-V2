/* strtoull - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <limits.h>
#include "parse.h"

unsigned long long px_strtoull(const char *restrict s, char **restrict endp, int base)
{
    const char *end;
    struct px_number n = px_parse(s, &end, base);
    unsigned long long v = (unsigned long long)n.magnitude;

    if (endp != NULL)
        *endp = (char *)end;
    if (n.overflow || n.magnitude > ULLONG_MAX) {
        errno = ERANGE;
        return ULLONG_MAX;
    }
    return n.negative ? -v : v;
}
