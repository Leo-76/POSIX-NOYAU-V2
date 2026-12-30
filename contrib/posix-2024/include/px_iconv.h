/* <iconv.h>; every function is prefixed with px_. */
#ifndef PX_ICONV_H
#define PX_ICONV_H

#include <stddef.h>

typedef struct px_iconv *px_iconv_t;

px_iconv_t px_iconv_open(const char *to, const char *from);
int px_iconv_close(px_iconv_t cd);
size_t px_iconv(px_iconv_t cd, char **restrict in, size_t *restrict inleft, char **restrict out, size_t *restrict outleft);

#endif
