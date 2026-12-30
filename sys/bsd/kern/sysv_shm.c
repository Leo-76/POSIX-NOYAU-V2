/* IPC System V : segments de memoire partagee.
   Un segment est un fichier sans nom en memoire : l'attacher le projette en MAP_SHARED. */
#include "sysv.h"

static struct segment { struct objet o; struct shmid_ds d; struct inode *ip; } segments[NIPC];

/* un segment est un fichier sans nom en memoire : l'attacher le projette en MAP_SHARED */
static int attaches(const struct inode *ip)
{
    int n = 0;
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].etat != ZOMBIE)
        for (int k = 0; k < NREGION; k++) { struct region *r = &procs[i].regions[k]; n += r->fin && r->shm && r->ip == ip && !r->off; }
    return n;
}
static struct segment *segment_de(const struct inode *ip)
{
    for (int i = 0; i < NIPC; i++) if (segments[i].o.pris && segments[i].ip == ip) return &segments[i];
    return NULL;
}
/* exec et exit detachent : on date le detachement */
void shm_detache_tout(struct proc *p)
{
    for (int k = 0; k < NREGION; k++) {
        struct region *r = &p->regions[k];
        struct segment *s = r->fin && r->shm ? segment_de(r->ip) : NULL;
        if (s) s->d.shm_dtime = maintenant(), s->d.shm_lpid = p->pid;
    }
}
long sys_shmget(key_t cle, u64 taille, int drapeaux)
{
    int cree; long r;
    if ((r = ipc_obtient(segments, sizeof *segments, cle, drapeaux, &cree)) < 0) return r;
    if (cree) {
        struct segment *s = &segments[r % NIPC];
        if (!taille || taille > SHMMAX) return -EINVAL;
        struct inode *ip = ialloc(S_IFREG | 0600, 0);
        if (!ip) return -ENOSPC;
        ip->size = taille;
        s->ip = iget(ip);
        memset(&s->d, 0, sizeof s->d);
        s->d.shm_segsz = taille; s->d.shm_cpid = cur->pid; s->d.shm_ctime = maintenant();
        s->o.pris = 1;
    } else if (taille > segments[r % NIPC].d.shm_segsz) return -EINVAL;
    return r;
}
long sys_shmat(int id, u64 adr, int drapeaux)
{
    struct segment *s = ipc_trouve(segments, sizeof *segments, id);
    if (!s) return -EINVAL;
    int lecture = drapeaux & SHM_RDONLY;
    if (ipc_acces(&s->o.perm, lecture ? 4 : 6)) return -EACCES;
    if (adr % PAGE) { if (!(drapeaux & SHM_RND)) return -EINVAL; adr &= ~(PAGE - 1); }
    long r = mmap_segment(s->ip, adr, lecture ? PROT_READ : PROT_READ | PROT_WRITE);
    if (r > 0) s->d.shm_atime = maintenant(), s->d.shm_lpid = cur->pid;
    return r;
}
long sys_shmctl(int id, int cmd, u64 u)
{
    struct segment *s;
    if (cmd == IPC_STAT_INDEX) {
        if (id < 0 || id >= NIPC) return -EINVAL;
        s = &segments[id];
        if (!s->o.pris) return -ENOENT;
    } else if (!(s = ipc_trouve(segments, sizeof *segments, id))) return -EINVAL;
    switch (cmd) {
    case IPC_STAT: case IPC_STAT_INDEX:
        if (cmd == IPC_STAT && ipc_acces(&s->o.perm, 4)) return -EACCES;
        s->d.shm_perm = s->o.perm; s->d.shm_nattch = attaches(s->ip);
        if (copyout(u, &s->d, sizeof s->d)) return -EFAULT;
        return cmd == IPC_STAT ? 0 : ipc_ident(&s->o.perm, id);
    case IPC_SET: {
        struct shmid_ds d;
        if (ipc_maitre(&s->o.perm)) return -EPERM;
        if (copyin(&d, u, sizeof d)) return -EFAULT;
        if (ipc_change_perm(&s->o.perm, &d.shm_perm)) return -EINVAL;
        s->d.shm_ctime = maintenant();
        return 0;
    }
    case IPC_RMID:                  /* les attachements gardent les pages jusqu'au dernier detachement */
        if (ipc_maitre(&s->o.perm)) return -EPERM;
        iput(s->ip); s->ip = NULL;
        ipc_libere(&s->o);
        return 0;
    }
    return -EINVAL;
}
long sys_shmdt(u64 adr)
{
    struct inode *ip = NULL;
    long e = mmap_detache(adr, &ip);
    struct segment *s = e ? NULL : segment_de(ip);
    if (s) s->d.shm_dtime = maintenant(), s->d.shm_lpid = cur->pid;
    return e;
}
