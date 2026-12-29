#include <string.h>
#include "programmes.h"
const uint8_t *programme(const char *nom, size_t *taille)
{
    for (const struct programme *p = programmes; p->nom; p++)
        if (!strcmp(p->nom, nom)) { *taille = (size_t)(p->fin - p->debut); return p->debut; }
    return NULL;
}
