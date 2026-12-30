/* hsearch - POSIX.1-2024, <search.h> */
#include "px_search.h"
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include "hash.h"

/* Open addressing with linear probing, FNV-1a hash. */
ENTRY *px_hsearch(ENTRY item, ACTION action)
{
    uint64_t h = 0xcbf29ce484222325ULL;
    size_t i;

    if (px_table.slot == NULL) {
        errno = ESRCH;
        return NULL;
    }
    for (const unsigned char *p = (const unsigned char *)item.key; *p != 0; p++)
        h = (h ^ *p) * 0x100000001b3ULL;
    i = h & (px_table.size - 1);
    for (size_t n = 0; n < px_table.size; n++, i = (i + 1) & (px_table.size - 1)) {
        ENTRY *e = &px_table.slot[i];

        if (e->key == NULL) {
            if (action == FIND)
                break;
            *e = item;
            px_table.used++;
            return e;
        }
        if (strcmp(e->key, item.key) == 0)
            return e;
    }
    errno = action == FIND ? ESRCH : ENOMEM;
    return NULL;
}
