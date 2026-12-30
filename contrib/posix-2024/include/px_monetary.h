/* <monetary.h>; every function is prefixed with px_. */
#ifndef PX_MONETARY_H
#define PX_MONETARY_H

#include <locale.h>
#include <monetary.h>
#include <stddef.h>
#include <sys/types.h>

ssize_t px_strfmon(char *restrict s, size_t max, const char *restrict fmt, ...);
ssize_t px_strfmon_l(char *restrict s, size_t max, locale_t loc, const char *restrict fmt, ...);

#endif
