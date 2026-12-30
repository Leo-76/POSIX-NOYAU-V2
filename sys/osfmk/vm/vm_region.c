/* les regions de l'espace d'un processus : programme, tas, projections, pile */
#include "k.h"
#include "mach/vm.h"

#define HAUT(x) (((x) + PAGE - 1) & ~(PAGE - 1))
#define CADRE(e) ((u64 *)((e) & 0x000ffffffffff000UL))
#define PILE_BAS (USER_PILE_HAUT - USER_PILE_PAGES * PAGE)

/* l'entree de page du programme a l'adresse va, ou 0 */
static u64 entree_de(struct proc *p, u64 va)
{
    u64 *pd = CADRE(CADRE(p->pml4[0])[1]), i = (va - USER_BASE) >> 21;
    if (!(pd[i] & 1)) return 0;
    u64 e = CADRE(pd[i])[(va >> 12) & 511];
    return e & 1 ? e : 0;
}
static unsigned presentes(struct proc *p, u64 debut, u64 fin)
{
    unsigned n = 0;
    for (u64 v = debut; v < fin; v += PAGE) n += entree_de(p, v) != 0;
    return n;
}

/* la premiere region qui finit apres a->adresse ; 0 s'il n'y en a plus */
int vm_region_suivante(struct proc *p, struct region_appel *a)
{
    u64 depuis = a->adresse < USER_BASE ? USER_BASE : a->adresse, debut = 0, fin = 0;
    struct vm_region_basic_info b;
    memset(&b, 0, sizeof b);
    b.max_protection = VM_PROT_READ | VM_PROT_WRITE | VM_PROT_EXECUTE;

    /* le programme : des suites de pages presentes de memes droits */
    u64 bout = HAUT(p->brk_debut);
    for (u64 v = USER_BASE; v < bout && !fin;) {
        u64 e = entree_de(p, v), w = v + PAGE;
        if (!e) { v = w; continue; }
        while (w < bout && entree_de(p, w) && (entree_de(p, w) & 2) == (e & 2)) w += PAGE;
        if (w > depuis) {
            debut = v; fin = w; b.genre = VM_GENRE_PROGRAMME;
            b.protection = VM_PROT_READ | VM_PROT_EXECUTE | (e & 2 ? VM_PROT_WRITE : 0);
        }
        v = w;
    }
    if (!fin && HAUT(p->brk) > bout && HAUT(p->brk) > depuis) {
        debut = bout; fin = HAUT(p->brk); b.genre = VM_GENRE_TAS;
        b.protection = VM_PROT_READ | VM_PROT_WRITE;
    }
    if (!fin) {
        struct region *k = NULL;
        for (int i = 0; i < NREGION; i++) {
            struct region *r = &p->regions[i];
            if (r->fin > depuis && (!k || r->debut < k->debut)) k = r;
        }
        if (k) {
            debut = k->debut; fin = k->fin; b.genre = VM_GENRE_PROJECTION;
            b.protection = k->prot; b.max_protection = k->max; b.shared = k->partage;
            b.inode = k->ip ? k->ip->ino : 0;
        }
    }
    if (!fin && USER_PILE_HAUT > depuis) {
        debut = PILE_BAS; fin = USER_PILE_HAUT; b.genre = VM_GENRE_PILE;
        b.protection = VM_PROT_READ | VM_PROT_WRITE;
    }
    if (!fin) return 0;
    b.resident_pages = presentes(p, debut, fin);
    a->adresse = debut;
    a->taille = fin - debut;
    a->info = b;
    return 1;
}

/* octets d'adresses occupes, et octets des pages presentes */
void vm_tailles(struct proc *p, unsigned long *virtuel, unsigned long *resident)
{
    struct region_appel a = { 0, 0, { 0 } };
    *virtuel = *resident = 0;
    while (vm_region_suivante(p, &a)) {
        *virtuel += a.taille;
        *resident += a.info.resident_pages * PAGE;
        a.adresse += a.taille;
    }
}
