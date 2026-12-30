/* priorites et limites des ressources */
#include "k.h"

/* getpriority rend nice + NZERO (toujours positif) ; who = 0 designe l'appelant */
static long priorite(int genre, int qui, int pose, int valeur)
{
    if (genre < PRIO_PROCESS || genre > PRIO_USER) return -EINVAL;
    if (!qui) qui = genre == PRIO_PROCESS ? cur->pid : genre == PRIO_PGRP ? cur->pgid : (int)cur->uid;
    if (valeur < -NZERO) valeur = -NZERO;
    if (valeur > NZERO - 1) valeur = NZERO - 1;
    int trouves = 0, mini = NZERO; long r = 0;
    for (int i = 0; i < NPROC; i++) {
        struct proc *p = &procs[i];
        if (p->etat == LIBRE || (genre == PRIO_PROCESS ? p->pid : genre == PRIO_PGRP ? p->pgid : (int)p->uid) != qui) continue;
        trouves++;
        if (!pose) { if (p->nice < mini) mini = p->nice; continue; }
        if (cur->euid && cur->euid != p->uid && cur->euid != p->euid) { r = -EPERM; continue; }
        if (cur->euid && valeur < p->nice) { r = -EACCES; continue; }
        p->nice = valeur;
    }
    if (!trouves) return -ESRCH;
    return pose ? r : mini + NZERO;
}

long resource_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    switch (c->rax) {
    case SYS_getpriority: return priorite((int)a, (int)b, 0, 0);
    case SYS_setpriority: return priorite((int)a, (int)b, 1, (int)d);
    case SYS_getrlimit: {                   /* a : resultat, b : la ressource */
        if (b >= 7) return -EINVAL;
        struct noyau_limite l = { cur->lim_fichier, cur->lim_fichier_max };
        if (b != 3) l = cur->lim[b];
        return copyout(a, &l, sizeof l);
    }
    case SYS_setrlimit: {
        struct noyau_limite l;
        if (b >= 7) return -EINVAL;
        if (copyin(&l, a, sizeof l)) return -EFAULT;
        if (l.cur > l.max) return -EINVAL;
        if (b == 3) {                       /* taille de fichier */
            if (l.max > TAILLE_MAX) l.max = TAILLE_MAX;
            if (l.cur > TAILLE_MAX) l.cur = TAILLE_MAX;
            if (l.max > cur->lim_fichier_max && cur->euid) return -EPERM;
            cur->lim_fichier = l.cur; cur->lim_fichier_max = l.max;
            return 0;
        }
        /* descripteurs et pile ont une taille fixe dans le noyau : "sans limite" veut dire celle-la */
        u64 plafond = b == 4 ? OPEN_MAX : b == 5 ? USER_PILE_PAGES * PAGE : ~0UL;
        if (l.max > plafond) l.max = plafond;
        if (l.cur > plafond) l.cur = plafond;
        if (l.max > cur->lim[b].max && cur->euid) return -EPERM;
        cur->lim[b] = l;
        return 0;
    }
    }
    return -ENOSYS;
}
