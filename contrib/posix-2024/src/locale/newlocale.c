/* newlocale - POSIX.1-2024, <locale.h> */
#include "px_locale.h"
#include <locale.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>

/* The handles are only meaningful to px_ functions, never to the libc. */
locale_t px_newlocale(int mask, const char *name, locale_t base)
{
    if ((mask & ~LC_ALL_MASK) != 0 || name == NULL) {
        errno = EINVAL;
        return (locale_t)0;
    }
    if (*name != '\0' && strcmp(name, "C") != 0 && strcmp(name, "POSIX") != 0) {
        errno = ENOENT;
        return (locale_t)0;
    }
    return base != (locale_t)0 ? base : (locale_t)malloc(1);
}
