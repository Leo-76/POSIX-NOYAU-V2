/* wctype_l - POSIX.1-2024, <wctype.h> */
#include "px_wctype.h"

wctype_t px_wctype_l(const char *property, locale_t loc)
{
    (void)loc;
    return px_wctype(property);
}
