/* hcreate - POSIX.1-2024, <search.h> */
#include "px_search.h"
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include "hash.h"

struct px_table px_table;

int px_hcreate(size_t nel)
{
    size_t size = 8;

    if (px_table.slot != NULL || nel > SIZE_MAX / 4) {
        errno = ENOMEM;
        return 0;
    }
    while (size < nel + nel / 2)
        size *= 2;
    px_table.slot = calloc(size, sizeof *px_table.slot);
    if (px_table.slot == NULL)
        return 0;
    px_table.size = size;
    px_table.used = 0;
    return 1;
}
