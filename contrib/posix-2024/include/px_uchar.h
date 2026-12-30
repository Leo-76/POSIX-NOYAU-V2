/* <uchar.h>; every function is prefixed with px_. */
#ifndef PX_UCHAR_H
#define PX_UCHAR_H

#include <uchar.h>
#include <stddef.h>

size_t px_mbrtoc32(char32_t *restrict out, const char *restrict s, size_t n, mbstate_t *restrict state);
size_t px_mbrtoc16(char16_t *restrict out, const char *restrict s, size_t n, mbstate_t *restrict state);
size_t px_c32rtomb(char *restrict s, char32_t c, mbstate_t *restrict state);
size_t px_c16rtomb(char *restrict s, char16_t c, mbstate_t *restrict state);

#endif
