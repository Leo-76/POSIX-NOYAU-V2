/* <inttypes.h>; every function is prefixed with px_. */
#ifndef PX_INTTYPES_H
#define PX_INTTYPES_H

#include <inttypes.h>

intmax_t px_imaxabs(intmax_t v);
imaxdiv_t px_imaxdiv(intmax_t num, intmax_t den);
intmax_t px_strtoimax(const char *restrict s, char **restrict end, int base);
uintmax_t px_strtoumax(const char *restrict s, char **restrict end, int base);

#endif
