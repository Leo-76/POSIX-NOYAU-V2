/* <search.h>; every function is prefixed with px_. */
#ifndef PX_SEARCH_H
#define PX_SEARCH_H

#include <search.h>
#include <stddef.h>

int px_hcreate(size_t nel);
void px_hdestroy(void);
ENTRY *px_hsearch(ENTRY item, ACTION action);
void px_insque(void *element, void *pred);
void *px_lfind(const void *key, const void *base, size_t *nelp, size_t width, int (*compar)(const void *, const void *));
void *px_lsearch(const void *key, void *base, size_t *nelp, size_t width, int (*compar)(const void *, const void *));
void px_remque(void *element);
void *px_tdelete(const void *restrict key, void **restrict rootp, int (*compar)(const void *, const void *));
void *px_tfind(const void *key, void *const *rootp, int (*compar)(const void *, const void *));
void *px_tsearch(const void *key, void **rootp, int (*compar)(const void *, const void *));
void px_twalk(const void *root, void (*action)(const void *, VISIT, int));

#endif
