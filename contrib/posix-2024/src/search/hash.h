#ifndef PX_HASH_H
#define PX_HASH_H

#include <search.h>
#include <stddef.h>

struct px_table {
    ENTRY *slot;        /* a NULL key marks an empty slot */
    size_t size, used;
};

extern struct px_table px_table;

#endif
