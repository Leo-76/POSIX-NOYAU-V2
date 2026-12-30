/* duplocale - POSIX.1-2024, <locale.h> */
#include "px_locale.h"
#include <locale.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>

locale_t px_duplocale(locale_t loc)
{
    (void)loc;
    return (locale_t)malloc(1);
}
