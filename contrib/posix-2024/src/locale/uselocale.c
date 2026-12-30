/* uselocale - POSIX.1-2024, <locale.h> */
#include "px_locale.h"
#include <locale.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>

locale_t px_uselocale(locale_t loc)
{
    static _Thread_local locale_t current;
    locale_t old = current ? current : LC_GLOBAL_LOCALE;

    if (loc != (locale_t)0)
        current = loc == LC_GLOBAL_LOCALE ? (locale_t)0 : loc;
    return old;
}
