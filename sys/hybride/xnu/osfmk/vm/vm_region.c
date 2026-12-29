/* les regions de l'espace d'un processus : programme, tas, projections, pile */
#include "../../xnu.h"

#define HAUT(x) (((x) + PAGE - 1) & ~(uint64_t)(PAGE - 1))

static unsigned long presentes(struct espace *e, uint64_t debut, uint64_t fin)
{
    unsigned long n = 0;
    for (uint64_t v = debut; v < fin; v += PAGE) n += esp_presente(e, v) != 0;
    return n;
}

/* la premiere region qui finit apres r->adresse ; 0 s'il n'y en a plus */
int vm_region_suivante(struct espace *e, struct region_info *r)
{
    uint64_t depuis = r->adresse < UBASE ? UBASE : r->adresse, debut = 0, fin = 0;
    int prot = VM_PROT_READ | VM_PROT_WRITE, genre = 0;

    /* le programme : des suites de pages presentes de memes droits */
    for (uint64_t v = UBASE; v < e->tas0 && !fin;) {
        int d = esp_presente(e, v);
        uint64_t w = v + PAGE;
        if (d) {
            while (w < e->tas0 && esp_presente(e, w) == d) w += PAGE;
            if (w > depuis) {
                debut = v; fin = w; genre = VM_GENRE_PROGRAMME;
                prot = VM_PROT_READ | (d & 2 ? VM_PROT_WRITE : VM_PROT_EXECUTE);
            }
        }
        v = w;
    }
    if (!fin && HAUT(e->tas) > e->tas0 && HAUT(e->tas) > depuis) { debut = e->tas0; fin = HAUT(e->tas); genre = VM_GENRE_TAS; }
    if (!fin) {
        struct region *k = NULL;
        for (int i = 0; i < NREGIONS; i++) {
            struct region *x = &e->regions[i];
            if (x->debut && x->fin > depuis && (!k || x->debut < k->debut)) k = x;
        }
        if (k) { debut = k->debut; fin = k->fin; genre = VM_GENRE_PROJECTION; prot = VM_PROT_READ | (k->ecrit ? VM_PROT_WRITE : 0); }
    }
    if (!fin && UFIN > depuis) { debut = UFIN - UPILE_TAILLE; fin = UFIN; genre = VM_GENRE_PILE; }
    if (!fin) return 0;
    *r = (struct region_info){ debut, fin - debut, presentes(e, debut, fin), prot, genre };
    return 1;
}
