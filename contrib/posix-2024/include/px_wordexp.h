/* <wordexp.h>; every function is prefixed with px_. */
#ifndef PX_WORDEXP_H
#define PX_WORDEXP_H

#include <wordexp.h>

void px_wordfree(wordexp_t *w);
int px_wordexp(const char *restrict words, wordexp_t *restrict w, int flags);

#endif
