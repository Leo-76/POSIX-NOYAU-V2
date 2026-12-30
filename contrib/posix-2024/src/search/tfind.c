/* tfind - POSIX.1-2024, <search.h> */
#include "px_search.h"
#include <stddef.h>
#include "tree.h"

void *px_tfind(const void *key, void *const *rootp,
               int (*compar)(const void *, const void *))
{
    struct px_node *n = rootp ? *rootp : NULL;

    while (n != NULL) {
        int r = compar(key, n->key);

        if (r == 0)
            return n;
        n = n->child[r > 0];
    }
    return NULL;
}
