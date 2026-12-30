/* memfd_create, mincore, mremap, madvise */
#include "linux.h"

#define HAUT(x) (((x) + PAGE - 1) & ~(PAGE - 1))

/* un fichier en memoire sans nom : il disparait a la derniere fermeture */
long sys_memfd_create(u64 unom, int drapeaux)
{
    char nom[NAME_MAX + 1];
    long r = copyinstr(nom, unom, sizeof nom);      /* le nom ne sert pas, il doit etre lisible */
    if (r < 0) return r == -ENAMETOOLONG ? -EINVAL : r;
    if (drapeaux & ~MFD_CLOEXEC) return -EINVAL;
    int fd = fd_libre(0);
    if (fd < 0) return fd;
    struct file *f = file_alloue();
    if (!f) return -ENFILE;
    struct inode *ip = ialloc(S_IFREG | 0600, 0);
    if (!ip) { file_lache(f); return -ENOSPC; }
    f->ip = iget(ip);
    f->flags = O_RDWR;
    cur->fd[fd] = f;
    if (drapeaux & MFD_CLOEXEC) cur->cloexec |= 1u << fd;
    return fd;
}

static struct region *region_contenant(u64 va)
{
    for (int i = 0; i < NREGION; i++) if (cur->regions[i].fin && va >= cur->regions[i].debut && va < cur->regions[i].fin) return &cur->regions[i];
    return NULL;
}

/* un octet par page de la projection : 1 si la page est en memoire */
long sys_mincore(u64 a, u64 long_, u64 uvec)
{
    if (a % PAGE) return -EINVAL;
    if (a < USER_BASE || a >= USER_TOP || long_ > USER_TOP - a) return -ENOMEM;
    for (u64 v = a, i = 0; v < a + long_; v += PAGE, i++) {
        u8 la = vm_phys(cur->pml4, v, 0) != 0;
        if (!la && !region_contenant(v)) return -ENOMEM;
        if (copyout(uvec + i, &la, 1)) return -EFAULT;
    }
    return 0;
}

static int libre(u64 a, u64 b)
{
    if (a < MMAP_BAS || b > MMAP_HAUT) return 0;
    for (int i = 0; i < NREGION; i++) if (cur->regions[i].fin && cur->regions[i].debut < b && cur->regions[i].fin > a) return 0;
    return 1;
}

static u64 place(u64 n)
{
    for (u64 a = MMAP_BAS; a + n <= MMAP_HAUT; a += PAGE) if (libre(a, a + n)) return a;
    return 0;
}

/* redimensionne une projection anonyme privee entiere ; rend sa nouvelle adresse */
long sys_mremap(u64 a, u64 ancienne, u64 neuve, int drapeaux)
{
    if (a % PAGE || !ancienne || !neuve || (drapeaux & ~MREMAP_MAYMOVE)) return -EINVAL;
    if (ancienne > MMAP_HAUT - MMAP_BAS || neuve > MMAP_HAUT - MMAP_BAS) return -ENOMEM;
    u64 o = HAUT(ancienne), n = HAUT(neuve);
    struct region *r = region_contenant(a);
    if (!r || r->debut != a || r->fin != a + o) return -EFAULT;
    if (r->ip || r->shm || r->partage) return -EINVAL;
    if (n == o) return (long)a;
    if (n < o) { long e = sys_munmap(a + n, o - n); return e ? e : (long)a; }
    if ((n - o) / PAGE >= pages_disponibles()) return -ENOMEM;
    u64 vers = a;
    if (!libre(a + o, a + n)) {
        if (!(drapeaux & MREMAP_MAYMOVE) || !(vers = place(n))) return -ENOMEM;
    }
    /* les pages ajoutees d'abord : en cas d'echec, rien n'a bouge */
    for (u64 v = o; v < n; v += PAGE) {
        void *p = page_alloc();
        if (!p || vm_pose(cur->pml4, vers + v, (u64)p, r->prot, 0)) {
            if (p) page_free(p);
            while (v > o) v -= PAGE, vm_retire(cur->pml4, vers + v);
            vm_active(cur->pml4);
            return -ENOMEM;
        }
    }
    if (vers != a) for (u64 v = 0; v < o; v += PAGE) {
        u64 ph = vm_phys(cur->pml4, a + v, 0);
        page_ref((void *)ph);
        if (vm_pose(cur->pml4, vers + v, ph, r->prot, 0)) {
            page_free((void *)ph);
            for (u64 w = 0; w < n; w += PAGE) vm_retire(cur->pml4, vers + w);
            vm_active(cur->pml4);
            return -ENOMEM;
        }
    }
    if (vers != a) for (u64 v = 0; v < o; v += PAGE) vm_retire(cur->pml4, a + v);
    r->debut = vers; r->fin = vers + n;
    vm_active(cur->pml4);
    return (long)vers;
}

/* MADV_DONTNEED : les pages anonymes privees relues sont a zero */
long sys_madvise(u64 a, u64 long_, int avis)
{
    if (a % PAGE || (avis != MADV_NORMAL && avis != MADV_DONTNEED)) return -EINVAL;
    if (a < USER_BASE || a >= USER_TOP || long_ > USER_TOP - a) return -ENOMEM;
    for (u64 v = a; v < a + long_; v += PAGE) {
        struct region *r = region_contenant(v);
        if (!r) return -ENOMEM;
        if (avis == MADV_DONTNEED && !r->ip && !r->partage) {
            u64 ph = vm_phys(cur->pml4, v, 0);
            if (ph) memset((void *)ph, 0, PAGE);
        }
    }
    return 0;
}
