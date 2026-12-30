/* insque - POSIX.1-2024, <search.h> */
#include "px_search.h"
#include <stddef.h>

struct link {
    struct link *next, *prev;
};

void px_insque(void *element, void *pred)
{
    struct link *e = element, *p = pred;

    if (p == NULL) {
        e->next = e->prev = NULL;
        return;
    }
    e->next = p->next;
    e->prev = p;
    p->next = e;
    if (e->next != NULL)
        e->next->prev = e;
}
