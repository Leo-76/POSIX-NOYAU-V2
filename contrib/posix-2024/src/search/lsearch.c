/* lsearch - POSIX.1-2024, <search.h> */
#include "px_search.h"
#include <string.h>

void *px_lsearch(const void *key, void *base, size_t *nelp, size_t width,
                 int (*compar)(const void *, const void *))
{
    void *found = px_lfind(key, base, nelp, width, compar);

    if (found != NULL)
        return found;
    found = (char *)base + *nelp * width;
    memcpy(found, key, width);
    (*nelp)++;
    return found;
}
