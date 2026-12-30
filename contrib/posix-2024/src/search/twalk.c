/* twalk - POSIX.1-2024, <search.h> */
#include "px_search.h"
#include <stddef.h>
#include "tree.h"

static void walk(const struct px_node *n, void (*action)(const void *, VISIT, int), int level)
{
    if (n->child[0] == NULL && n->child[1] == NULL) {
        action(n, leaf, level);
        return;
    }
    action(n, preorder, level);
    if (n->child[0] != NULL)
        walk(n->child[0], action, level + 1);
    action(n, postorder, level);
    if (n->child[1] != NULL)
        walk(n->child[1], action, level + 1);
    action(n, endorder, level);
}

void px_twalk(const void *root, void (*action)(const void *, VISIT, int))
{
    if (root != NULL && action != NULL)
        walk(root, action, 0);
}
