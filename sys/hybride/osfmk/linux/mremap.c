/* mremap */
#include "linux.h"

/* redimensionne une projection entiere ; rend sa nouvelle adresse */
long sys_mremap(uint64_t a, uint64_t ancienne, uint64_t neuve, int drapeaux)
{
    struct espace *e = courant->esp;
    if (a % PAGE || !ancienne || !neuve || (drapeaux & ~MREMAP_MAYMOVE)) return -EINVAL;
    if (ancienne > PROJ_MAX || neuve > PROJ_MAX) return -ENOMEM;
    uint64_t o = HAUT(ancienne), n = HAUT(neuve);
    struct region *r = esp_region(e, a);
    if (!r || r->debut != a || r->fin != a + o) return -EFAULT;
    if (n == o) return (long)a;
    if (n < o) { esp_oublie_pages(e, a + n, a + o); r->fin = a + n; return (long)a; }
    if (proj_libre(e, a, a + n, r)) { r->fin = a + n; return (long)a; }
    uint64_t vers;
    if (!(drapeaux & MREMAP_MAYMOVE) || !(vers = proj_place(e, n))) return -ENOMEM;
    if (esp_deplace(e, a, vers, o)) return -ENOMEM;
    r->debut = vers; r->fin = vers + n;
    return (long)vers;
}

