/* wctype - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"
#include <string.h>

/* A class handle is its index in this list, plus one. */
wctype_t px_wctype(const char *property)
{
    static const char *const names[] = {"alnum", "alpha", "blank", "cntrl", "digit", "graph", "lower", "print", "punct", "space", "upper", "xdigit"};

    for (size_t i = 0; i < sizeof names / sizeof *names; i++)
        if (strcmp(property, names[i]) == 0)
            return (wctype_t)(i + 1);
    return 0;
}
