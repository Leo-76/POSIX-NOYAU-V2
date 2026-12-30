#ifndef PX_NARROW_H
#define PX_NARROW_H

#include <wchar.h>

/* Byte copy of s up to the first non-ASCII character; free() the result. */
char *px_narrow(const wchar_t *s);

#endif
