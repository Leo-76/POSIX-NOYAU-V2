/* tdelete - POSIX.1-2024, <search.h> */
#include "px_search.h"
#include <stdlib.h>
#include "tree.h"

/* Returns the parent of the removed node (the root itself if it had none). */
void *px_tdelete(const void *restrict key, void **restrict rootp,
                 int (*compar)(const void *, const void *))
{
    struct px_node **path[96], **link, *node, *parent;
    int depth = 0, r;

    if (rootp == NULL || *rootp == NULL)
        return NULL;
    link = (struct px_node **)rootp;
    while ((r = compar(key, (*link)->key)) != 0) {
        path[depth++] = link;
        link = &(*link)->child[r > 0];
        if (*link == NULL)
            return NULL;
    }
    node = *link;
    parent = depth > 0 ? *path[depth - 1] : node;

    if (node->child[0] != NULL && node->child[1] != NULL) {
        /* move the successor node into the removed node's place */
        struct px_node **succ = &node->child[1], *s;
        int at = depth;

        path[depth++] = link;
        while ((*succ)->child[0] != NULL) {
            path[depth++] = succ;
            succ = &(*succ)->child[0];
        }
        s = *succ;
        *succ = s->child[1];
        s->child[0] = node->child[0];
        s->child[1] = node->child[1];
        s->height = node->height;
        *link = s;
        if (depth > at + 1)
            path[at + 1] = &s->child[1];
    } else {
        *link = node->child[node->child[0] == NULL];
    }
    if (parent == node)
        parent = *(struct px_node **)rootp;
    free(node);
    while (depth > 0)
        px_rebalance(path[--depth]);
    return parent ? (void *)parent : (void *)rootp;
}
