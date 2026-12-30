/* brk, mmap, munmap, mprotect, msync, mlock. Les regions elles-memes sont dans sys/vm/mmap.
   MAP_SHARED sur un fichier projette les pages memes du fichier (il vit en memoire) : read,
   write et les projections voient la meme chose. */
#include "k.h"
#include "../../vm/mmap.h"

long sys_mmap(u64 u)
{
    struct mmap_args m;
    if (copyin(&m, u, sizeof m)) return -EFAULT;
    int type = m.drapeaux & (MAP_SHARED | MAP_PRIVATE);
    if (!m.longueur || (type != MAP_SHARED && type != MAP_PRIVATE) || (m.prot & ~7)) return -EINVAL;
    if (!(m.drapeaux & MAP_ANONYMOUS) && (u64)m.decalage + m.longueur < m.longueur) return -EOVERFLOW;
    if (m.longueur > MMAP_HAUT - MMAP_BAS) return -ENOMEM;
    u64 n = HAUT(m.longueur);
    struct inode *ip = NULL; int max = PROT_READ | PROT_WRITE | PROT_EXEC;
    if (!(m.drapeaux & MAP_ANONYMOUS)) {
        struct file *f = fd_get(m.fd);
        if (!f) return -EBADF;
        if (m.decalage % (long)PAGE) return -EINVAL;
        if (f->pipe || !f->ip) return -ENODEV;
        if ((f->flags & O_ACCMODE) == O_WRONLY) return -EACCES;
        if (type == MAP_SHARED && (f->flags & O_ACCMODE) != O_RDWR) { if (m.prot & PROT_WRITE) return -EACCES; max &= ~PROT_WRITE; }
        if (S_ISCHR(f->ip->mode) && f->ip->rdev == 3) ip = NULL;       /* /dev/zero */
        else if (!S_ISREG(f->ip->mode)) return -ENODEV;
        else ip = f->ip;
        if (m.decalage < 0 || (u64)m.decalage > (1UL << 40)) return -EOVERFLOW;
        if (ip && (u64)m.decalage + n > 512 * PAGE) return -ENXIO;
    }
    u64 a;
    if (m.drapeaux & MAP_FIXED) {
        a = m.adresse;
        if (a % PAGE) return -EINVAL;
        if (a < MMAP_BAS || a + n > MMAP_HAUT || a + n < a) return -ENOMEM;
        if (region_coupe(a) || region_coupe(a + n)) return -ENOMEM;
        region_retire(a, a + n);
    } else {
        a = m.adresse & ~(PAGE - 1);
        if (!(a >= MMAP_BAS && a < MMAP_HAUT && a + n <= MMAP_HAUT && region_libre_entre(a, a + n))) a = region_cherche_place(n);
        if (!a) return -ENOMEM;
    }
    if (vm_taille(cur) + n > cur->lim[6].cur) return -ENOMEM;
    struct region *r = region_libre();
    if (!r) return -ENOMEM;
    if (!ip && n / PAGE >= pages_disponibles()) return -ENOMEM;
    *r = (struct region){ a, a + n, ip ? (u64)m.decalage : 0, ip ? iget(ip) : NULL, (u8)m.prot, (u8)max, type == MAP_SHARED, 0 };
    for (u64 v = a; v < a + n; v += PAGE) {
        int e = 0;
        if (ip && type == MAP_SHARED) e = region_pose_partagee(r, v);
        else {
            void *p = page_alloc();
            if (!p) e = -ENOMEM;
            else {
                if (ip) inode_lit(ip, p, r->off + (v - a), PAGE);
                e = vm_pose(cur->pml4, v, (u64)p, m.prot, type == MAP_SHARED);
                if (e) page_free(p);
            }
        }
        if (e) { region_retire(a, a + n); return e; }
    }
    if (ip) ip->atime = maintenant();
    vm_active(cur->pml4);
    return (long)a;
}
long sys_munmap(u64 a, u64 long_)
{
    if (a % PAGE || !long_ || a < USER_BASE || a >= USER_TOP || long_ > USER_TOP - a) return -EINVAL;
    u64 b = a + HAUT(long_);
    if (region_coupe(a) || region_coupe(b)) return -ENOMEM;
    region_retire(a, b);
    vm_active(cur->pml4);
    return 0;
}
long sys_mprotect(u64 a, u64 long_, u64 prot)
{
    if (a % PAGE || (prot & ~7UL)) return -EINVAL;
    if (!long_) return 0;
    if (a < USER_BASE || a >= USER_TOP || long_ > USER_TOP - a) return -ENOMEM;
    u64 b = a + HAUT(long_);
    if (!region_couverte(a, b)) return -ENOMEM;
    for (u64 v = a; v < b;) { struct region *r = region_de(v); if (prot & ~(u64)r->max) return -EACCES; v = r->fin; }
    if (region_coupe(a) || region_coupe(b)) return -ENOMEM;
    for (u64 v = a; v < b;) {
        struct region *r = region_de(v);
        r->prot = (u8)prot;
        for (; v < r->fin; v += PAGE) vm_droits(cur->pml4, v, region_prot_partagee(r));
    }
    vm_active(cur->pml4);
    return 0;
}
long sys_msync(u64 a, u64 long_, u64 f)
{
    if (a % PAGE || (f & ~7UL) || ((f & MS_ASYNC) && (f & MS_SYNC))) return -EINVAL;
    if (a < USER_BASE || a >= USER_TOP || long_ > USER_TOP - a || !region_couverte(a, a + HAUT(long_))) return -ENOMEM;
    for (u64 v = a; v < a + long_;) {
        struct region *r = region_de(v);
        if (r->ip && r->partage && (r->prot & PROT_WRITE)) r->ip->mtime = r->ip->ctime = maintenant();
        v = r->fin;
    }
    if (f & MS_SYNC) disque_sync();
    return 0;
}
/* mlock : les pages presentes ne partiront plus dans l'echange (munlock ne les relache pas) */
long sys_mlock(u64 a, u64 long_)
{
    if (!long_) return 0;
    if (a < USER_BASE || a >= USER_TOP || long_ > USER_TOP - a) return -ENOMEM;
    for (u64 v = a & ~(PAGE - 1); v < a + long_; v += PAGE) {
        if (!vm_phys(cur->pml4, v, 0)) return -ENOMEM;
        vm_epingle(cur->pml4, v);
    }
    return 0;
}

long mman_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    switch (c->rax) {
    case SYS_brk: {
        if (a < cur->brk_debut || a > cur->brk_debut + 0x4000000) return (long)cur->brk;
        if (a > cur->brk && (a - cur->brk_debut > cur->lim[2].cur || vm_taille(cur) + (a - cur->brk) > cur->lim[6].cur)) return (long)cur->brk;
        for (u64 v = (cur->brk + PAGE - 1) & ~(PAGE - 1); v < a; v += PAGE)
            if (vm_map(cur->pml4, v, 1)) return (long)cur->brk;
        cur->brk = a;               /* les pages liberees restent projetees jusqu'a exec ou exit */
        return (long)a;
    }
    case SYS_mmap: return sys_mmap(a);
    case SYS_munmap: return sys_munmap(a, b);
    case SYS_mprotect: return sys_mprotect(a, b, d);
    case SYS_msync: return sys_msync(a, b, d);
    case SYS_mlock: return sys_mlock(a, b);
    }
    return -ENOSYS;
}
