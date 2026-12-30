#include <string.h>
#include "cache.h"
static void retire(struct tampon *t) { t->lprec->lsuiv = t->lsuiv; t->lsuiv->lprec = t->lprec; }
static void en_queue(struct cache *c, struct tampon *t)
{
    t->lsuiv = &c->libre; t->lprec = c->libre.lprec; c->libre.lprec->lsuiv = t; c->libre.lprec = t;
}
void cache_init(struct cache *c, unsigned char *disque, int nblocs)
{
    memset(c, 0, sizeof *c);
    c->disque = disque; c->nblocs = nblocs; c->libre.lprec = c->libre.lsuiv = &c->libre;
    for (int i = 0; i < NTAMPONS; i++) { c->t[i].bloc = -1; en_queue(c, &c->t[i]); }
}
static void ecrit(struct cache *c, struct tampon *t)
{
    memcpy(c->disque + (size_t)t->bloc * TBLOC, t->d, TBLOC); t->sale = 0; c->ecritures++;
}
struct tampon *cache_lit(struct cache *c, int bloc)
{
    if (bloc < 0 || bloc >= c->nblocs) return 0;
    struct tampon *t = c->hache[bloc % NHACHE];
    while (t && t->bloc != bloc) t = t->hsuiv;
    if (!t) {
        t = c->libre.lsuiv;
        if (t == &c->libre) return 0;
        if (t->sale) ecrit(c, t);                 /* l'ecriture differee se paie ici */
        if (t->bloc >= 0) {
            struct tampon **p = &c->hache[t->bloc % NHACHE];
            while (*p != t) p = &(*p)->hsuiv;
            *p = t->hsuiv;
        }
        t->bloc = bloc; t->valide = 0; t->hsuiv = c->hache[bloc % NHACHE]; c->hache[bloc % NHACHE] = t;
    }
    if (!t->pris++) retire(t);
    if (!t->valide) { memcpy(t->d, c->disque + (size_t)bloc * TBLOC, TBLOC); t->valide = 1; c->lectures++; }
    return t;
}
void cache_rend(struct cache *c, struct tampon *t, int modifie)
{
    t->sale |= modifie;
    if (!--t->pris) en_queue(c, t);
}
void cache_sync(struct cache *c) { for (int i = 0; i < NTAMPONS; i++) if (c->t[i].sale) ecrit(c, &c->t[i]); }
