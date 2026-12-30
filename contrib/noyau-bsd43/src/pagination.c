#include <string.h>
#include "pagination.h"
void vm_init(struct vm *v, int ncadres, int ecartement)
{
    memset(v, 0, sizeof *v);
    v->ncadres = ncadres < 1 ? 1 : ncadres > MAXCADRES ? MAXCADRES : ncadres;
    v->ecartement = ecartement % v->ncadres;
}
/* L'aiguille avant efface le bit de reference ; l'aiguille arriere reprend le cadre reste inutilise */
static int victime(struct vm *v)
{
    for (int i = 0; i < v->ncadres; i++) if (!v->c[i].pris) return i;
    for (;;) {
        int arriere = v->aiguille, avant = (arriere + v->ecartement) % v->ncadres;
        v->c[avant].reference = 0;
        v->aiguille = (arriere + 1) % v->ncadres;
        if (!v->c[arriere].reference) return arriere;
    }
}
static int charge(struct vm *v, int esp, int page)
{
    struct pte *e = &v->table[esp][page];
    if (e->present) return e->cadre;
    v->fautes++;
    int n = victime(v); struct cadre *c = &v->c[n];
    if (c->pris) {
        struct pte *a = &v->table[c->esp][c->page];
        if (c->modifie) { memcpy(v->echange[c->esp][c->page], v->mem[n], TPAGE); a->ecart = 1; v->ecritures++; }
        a->present = 0;
    }
    if (e->ecart) memcpy(v->mem[n], v->echange[esp][page], TPAGE); else memset(v->mem[n], 0, TPAGE);
    c->esp = esp; c->page = page; c->pris = 1; c->modifie = 0; c->reference = 1;
    e->cadre = n; e->present = 1;
    return n;
}
static int acces(struct vm *v, int esp, unsigned adr, int ecrit)
{
    if (esp < 0 || esp >= NESPACES || adr / TPAGE >= NPAGES) return -1;
    int n = charge(v, esp, adr / TPAGE);
    v->c[n].reference = 1; v->c[n].modifie |= ecrit;
    return n;
}
int vm_lit(struct vm *v, int esp, unsigned adr) { int n = acces(v, esp, adr, 0); return n < 0 ? -1 : v->mem[n][adr % TPAGE]; }
int vm_ecrit(struct vm *v, int esp, unsigned adr, unsigned char x)
{
    int n = acces(v, esp, adr, 1);
    if (n < 0) return -1;
    v->mem[n][adr % TPAGE] = x;
    return 0;
}
