#ifndef PX_TREE_H
#define PX_TREE_H

/* AVL node. The key is first: POSIX lets callers read it through the node pointer. */
struct px_node {
    const void *key;
    struct px_node *child[2];
    int height;
};

void px_rebalance(struct px_node **link);

#endif
