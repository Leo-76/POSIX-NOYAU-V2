/* <glob.h>; every function is prefixed with px_. */
#ifndef PX_GLOB_H
#define PX_GLOB_H

#include <glob.h>

int px_glob(const char *restrict pattern, int flags, int (*on_error)(const char *, int), glob_t *restrict g);
void px_globfree(glob_t *g);

#endif
