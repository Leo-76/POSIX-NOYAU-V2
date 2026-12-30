#include <stdlib.h>
#include <string.h>
#include "memoire.h"
static struct page *neuve(const struct page *m)
{
    struct page *p = calloc(1, sizeof *p);
    if (p) { if (m) memcpy(p->d, m->d, MP); p->refs = 1; }
    return p;
}
static void rend(struct page *p) { if (p && !--p->refs) free(p); }
int mm_projette(struct espace *e, int page, struct objet *o, int i, int partage)
{
    if (page < 0 || page >= MNP || i < 0 || i >= MNP || e->p[page]) return -1;
    if (o && !o->p[i] && !(o->p[i] = neuve(0))) return -1;
    struct page *p = o ? o->p[i] : neuve(0);
    if (!p) return -1;
    if (o) p->refs++;
    e->p[page] = p; e->o[page] = o; e->partage[page] = partage;
    return 0;
}
int mm_lit(struct espace *e, unsigned a) { return a / MP < MNP && e->p[a / MP] ? e->p[a / MP]->d[a % MP] : -1; }
int mm_ecrit(struct espace *e, unsigned a, unsigned char x)
{
    unsigned n = a / MP;
    if (n >= MNP || !e->p[n]) return -1;
    if (!e->partage[n] && e->p[n]->refs > 1) {          /* faute d'ecriture : on copie */
        struct page *c = neuve(e->p[n]);
        if (!c) return -1;
        rend(e->p[n]); e->p[n] = c;
    }
    e->p[n]->d[a % MP] = x;
    return 0;
}
int mm_fork(const struct espace *p, struct espace *f)
{
    *f = *p;
    for (int i = 0; i < MNP; i++) if (f->p[i]) f->p[i]->refs++;
    return 0;
}
void mm_libere(struct espace *e) { for (int i = 0; i < MNP; i++) rend(e->p[i]); memset(e, 0, sizeof *e); }
void mm_objet_libere(struct objet *o) { for (int i = 0; i < MNP; i++) rend(o->p[i]); memset(o, 0, sizeof *o); }
