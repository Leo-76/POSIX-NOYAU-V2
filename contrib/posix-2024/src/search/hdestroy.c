/* hdestroy - POSIX.1-2024, <search.h> */
#include "px_search.h"
#include <stdlib.h>
#include "hash.h"

/* Keys and data belong to the caller and are not freed. */
void px_hdestroy(void)
{
    free(px_table.slot);
    px_table.slot = NULL;
    px_table.size = px_table.used = 0;
}
