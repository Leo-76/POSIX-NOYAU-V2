/* ce que le noyau dit de ses processus, de leurs fichiers et de la memoire */
#include "k.h"

/* un utilisateur ordinaire ne voit que ses processus */
static long liste_fichiers(u64 u, u64 max)
{
    u64 n = 0;
    for (int i = 0; i < NPROC; i++) {
        struct proc *p = &procs[i];
        if (p->etat == LIBRE || p->etat == ZOMBIE || (cur->euid && p->uid != cur->uid)) continue;
        for (int k = -1; k < OPEN_MAX + NREGION; k++) {
            struct inode *ip = k < 0 ? p->cwd : k < OPEN_MAX ? (p->fd[k] ? p->fd[k]->ip : NULL) : p->regions[k - OPEN_MAX].ip;
            if (!ip) continue;
            struct fichinfo fi = { p->pid, p->uid, 1 + ip->disque, ip->ino, k < 0 ? 'c' : k < OPEN_MAX ? 'f' : 'm' };
            if (n < max && copyout(u + n * sizeof fi, &fi, sizeof fi)) return -EFAULT;
            n++;
        }
    }
    return (long)n;
}

long info_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi;
    switch (c->rax) {
    case SYS_fichiers: return liste_fichiers(a, b);
    case SYS_procliste: {
        long n = 0;
        for (int i = 0; i < NPROC && n < (long)b; i++) {
            struct proc *p = &procs[i];
            if (p->etat == LIBRE) continue;
            struct procinfo pi = { p->pid, p->ppid, p->pgid, p->sid, p->uid, p->etat == ZOMBIE, p->utime + p->stime, "", p->gid, p->euid, p->nice, tics - p->debut, tty_de_session(p->sid), vm_taille(p) / 1024 };
            memcpy(pi.nom, p->nom, sizeof pi.nom);
            if (copyout(a + n * sizeof pi, &pi, sizeof pi)) return -EFAULT;
            n++;
        }
        return n;
    }
    case SYS_meminfo: {
        struct meminfo m = { pages_libres(), pages_totales(), 0, fs_nb_inodes(), nb_fichiers() };
        for (int i = 0; i < NPROC; i++) m.procs += procs[i].etat != LIBRE;
        return copyout(a, &m, sizeof m);
    }
    }
    return -ENOSYS;
}
