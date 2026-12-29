/* madvise */
#include "linux.h"

/* MADV_DONTNEED : les pages du tas et des projections se relisent a zero */
long sys_madvise(uint64_t a, uint64_t taille, int avis)
{
    struct espace *e = courant->esp;
    if (a % PAGE || (avis != MADV_NORMAL && avis != MADV_DONTNEED)) return -EINVAL;
    if (a < UBASE || a >= UFIN || taille > UFIN - a) return -ENOMEM;
    uint64_t fin = a + HAUT(taille);
    for (uint64_t v = a; v < fin; v += PAGE)
        if (!esp_region(e, v) && !(v >= e->tas0 && v < e->tas)) return -ENOMEM;
    if (avis == MADV_DONTNEED) esp_oublie_pages(e, a, fin);
    return 0;
}
