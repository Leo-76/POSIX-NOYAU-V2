/* getlocalename_l - POSIX.1-2024, <locale.h> */
#include "px_locale.h"
#include <locale.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>

const char *px_getlocalename_l(int category, locale_t loc)
{
    (void)loc;
    return category >= LC_CTYPE && category < LC_ALL ? "C" : "";
}
