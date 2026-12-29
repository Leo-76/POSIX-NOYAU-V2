/* memfd_create, mincore, mremap, madvise ; et mmap/munmap anonymes, que le noyau n'avait pas */
#include "linux.h"

#define HAUT(x) (((x) + PAGE - 1) & ~(uint64_t)(PAGE - 1))
#define PROJ_MAX (16u << 20)                    /* une projection au plus */

/* les fichiers sans nom sont ranges dans un dossier hors de l'arbre, jusqu'a leur derniere fermeture */
static struct vnode *anonymes;

long sys_memfd_create(uint64_t unom, int drapeaux)
{
    static unsigned numero;
    char nom[24], ignore[64];
    if (chaine_de(ignore, unom, sizeof ignore) < 0) return -EFAULT;   /* le nom ne sert pas */
    if (drapeaux) return -EINVAL;
    if (!anonymes && !(anonymes = v_racine())) return -ENOMEM;
    ksnprintf(nom, sizeof nom, "memfd%u", ++numero);
    struct vnode *v = v_cree(anonymes, nom, 0);
    if (!v) return -ENOMEM;
    int fd = fd_ouvre(&courant->fd, v, F_LECTURE | F_ECRITURE);
    if (fd < 0) { anonymes->ops->supprime(anonymes, nom); return -ENFILE; }
    return fd;
}

void memfd_oublie(struct vnode *v)
{
    if (!anonymes || v->ouvert) return;
    for (struct vnode *x = anonymes->fils; x; x = x->frere) if (x == v) {
        char nom[VNOM];
        strlcpy(nom, v->nom, sizeof nom);
        xattr_oublie(v);
        anonymes->ops->supprime(anonymes, nom);
        return;
    }
}

static int libre(struct espace *e, uint64_t a, uint64_t b, const struct region *sauf)
{
    if (a < PROJ_BAS || b > PROJ_HAUT) return 0;
    for (int i = 0; i < NREGIONS; i++) {
        struct region *r = &e->regions[i];
        if (r != sauf && r->debut && r->debut < b && r->fin > a) return 0;
    }
    return 1;
}

static uint64_t place(struct espace *e, uint64_t n)
{
    for (uint64_t a = PROJ_BAS; a + n <= PROJ_HAUT; a += PAGE) if (libre(e, a, a + n, NULL)) return a;
    return 0;
}

/* projection anonyme privee ; rend son adresse */
long sys_mmap(uint64_t taille, int prot)
{
    if (!taille || taille > PROJ_MAX || !(prot & PROT_READ) || prot & ~(PROT_READ | PROT_WRITE)) return -EINVAL;
    struct espace *e = courant->esp;
    uint64_t n = HAUT(taille), a = place(e, n);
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

/* un octet par page : 1 si la page est en memoire ou dans l'echange */
long sys_mincore(uint64_t a, uint64_t taille, uint64_t uvec)
{
    if (a % PAGE) return -EINVAL;
    if (a < UBASE || a >= UFIN || taille > UFIN - a) return -ENOMEM;
    for (uint64_t v = a, i = 0; v < a + taille; v += PAGE, i++) {
        uint8_t la = esp_presente(courant->esp, v) != 0;
        if (!la && !esp_region(courant->esp, v) && !(v >= courant->esp->tas0 && v < courant->esp->tas)) return -ENOMEM;
        if (copie_vers(uvec + i, &la, 1)) return -EFAULT;
    }
    return 0;
}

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
    if (libre(e, a, a + n, r)) { r->fin = a + n; return (long)a; }
    uint64_t vers;
    if (!(drapeaux & MREMAP_MAYMOVE) || !(vers = place(e, n))) return -ENOMEM;
    if (esp_deplace(e, a, vers, o)) return -ENOMEM;
    r->debut = vers; r->fin = vers + n;
    return (long)vers;
}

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
