/* freelocale - POSIX.1-2024, <locale.h> */
#include "px_locale.h"
#include <locale.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>

void px_freelocale(locale_t loc)
{
    free((void *)loc);
}
