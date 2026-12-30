/* tsearch - POSIX.1-2024, <search.h> */
#include "px_search.h"
#include <search.h>
#include <stdlib.h>
#include "tree.h"

#define MAX_DEPTH 96        /* an AVL tree of 2^64 nodes is shallower */

static int height(const struct px_node *n)
{
    return n ? n->height : 0;
}

static void update(struct px_node *n)
{
    int a = height(n->child[0]), b = height(n->child[1]);

    n->height = 1 + (a > b ? a : b);
}

/* Lifts child[side] above *link. */
static void rotate(struct px_node **link, int side)
{
    struct px_node *n = *link, *c = n->child[side];

    n->child[side] = c->child[!side];
    c->child[!side] = n;
    update(n);
    update(c);
    *link = c;
}

void px_rebalance(struct px_node **link)
{
    struct px_node *n = *link;
    int diff = height(n->child[1]) - height(n->child[0]);
    int side = diff > 0;

    if (diff >= -1 && diff <= 1) {
        update(n);
        return;
    }
    if (height(n->child[side]->child[!side]) > height(n->child[side]->child[side]))
        rotate(&n->child[side], !side);
    rotate(link, side);
}

void *px_tsearch(const void *key, void **rootp,
                 int (*compar)(const void *, const void *))
{
    struct px_node **path[MAX_DEPTH], **link, *node;
    int depth = 0;

    if (rootp == NULL)
        return NULL;
    for (link = (struct px_node **)rootp; *link != NULL;) {
        int r = compar(key, (*link)->key);

        if (r == 0)
            return *link;
        path[depth++] = link;
        link = &(*link)->child[r > 0];
    }
    node = malloc(sizeof *node);
    if (node == NULL)
        return NULL;
    node->key = key;
    node->child[0] = node->child[1] = NULL;
    node->height = 1;
    *link = node;
    while (depth > 0)
        px_rebalance(path[--depth]);
    return node;
}
