/* strtoul - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>
#include <limits.h>
#include "parse.h"

unsigned long px_strtoul(const char *restrict s, char **restrict endp, int base)
{
    const char *end;
    struct px_number n = px_parse(s, &end, base);
    unsigned long v = (unsigned long)n.magnitude;

    if (endp != NULL)
        *endp = (char *)end;
    if (n.overflow || n.magnitude > ULONG_MAX) {
        errno = ERANGE;
        return ULONG_MAX;
    }
    return n.negative ? -v : v;
}
