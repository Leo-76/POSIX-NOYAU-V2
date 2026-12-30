/* remque - POSIX.1-2024, <search.h> */
#include "px_search.h"
#include <stddef.h>

struct link {
    struct link *next, *prev;
};

void px_remque(void *element)
{
    struct link *e = element;

    if (e->next != NULL)
        e->next->prev = e->prev;
    if (e->prev != NULL)
        e->prev->next = e->next;
}
