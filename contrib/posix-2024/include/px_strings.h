/* Subset of <strings.h>; every function is prefixed with px_. */
#ifndef PX_STRINGS_H
#define PX_STRINGS_H

#include <stddef.h>
#include <locale.h>

int px_ffs(int value);
int px_ffsl(long value);
int px_ffsll(long long value);
int px_strcasecmp(const char *a, const char *b);
int px_strcasecmp_l(const char *a, const char *b, locale_t loc);
int px_strncasecmp(const char *a, const char *b, size_t n);
int px_strncasecmp_l(const char *a, const char *b, size_t n, locale_t loc);

#endif
