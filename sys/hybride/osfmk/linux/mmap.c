/* mmap et munmap anonymes */
#include "linux.h"

int proj_libre(struct espace *e, uint64_t a, uint64_t b, const struct region *sauf)
{
    if (a < PROJ_BAS || b > PROJ_HAUT) return 0;
    for (int i = 0; i < NREGIONS; i++) {
        struct region *r = &e->regions[i];
        if (r != sauf && r->debut && r->debut < b && r->fin > a) return 0;
    }
    return 1;
}

uint64_t proj_place(struct espace *e, uint64_t n)
{
    for (uint64_t a = PROJ_BAS; a + n <= PROJ_HAUT; a += PAGE) if (proj_libre(e, a, a + n, NULL)) return a;
    return 0;
}

/* projection anonyme privee ; rend son adresse */
long sys_mmap(uint64_t taille, int prot)
{
    if (!taille || taille > PROJ_MAX || !(prot & PROT_READ) || prot & ~(PROT_READ | PROT_WRITE)) return -EINVAL;
    struct espace *e = courant->esp;
    uint64_t n = HAUT(taille), a = proj_place(e, n);
    for (int i = 0; a && i < NREGIONS; i++) if (!e->regions[i].debut) {
        e->regions[i] = (struct region){ a, a + n, prot & PROT_WRITE };
        return (long)a;
    }
    return -ENOMEM;
}

/* seulement une projection entiere, ou sa fin */
long sys_munmap(uint64_t a, uint64_t taille)
{
    struct espace *e = courant->esp;
    struct region *r = esp_region(e, a);
    if (a % PAGE || !taille || taille > PROJ_MAX || !r || a + HAUT(taille) != r->fin) return -EINVAL;
    esp_oublie_pages(e, a, r->fin);
    if (a == r->debut) r->debut = r->fin = 0;
    else r->fin = a;
    return 0;
}

