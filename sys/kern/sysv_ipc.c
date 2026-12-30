/* IPC System V : files de messages, ensembles de semaphores, segments de memoire partagee.
   Le noyau n'est pas preemptible : chaque operation est atomique entre deux attentes.
   Ici : la partie commune (identifiants, droits) et l'aiguillage des appels. */
#include "sysv.h"

/* identifiant : numero de reutilisation et place */
int ipc_ident(const struct ipc_perm *p, int i) { return (int)p->__seq * NIPC + i; }
void *ipc_trouve(void *base, u64 pas, int id)
{
    if (id < 0) return NULL;
    struct objet *o = (struct objet *)((char *)base + (u64)(id % NIPC) * pas);
    return o->pris && (int)o->perm.__seq == id / NIPC ? o : NULL;
}
void ipc_libere(struct objet *o) { o->pris = 0; o->perm.__seq = (o->perm.__seq + 1) & 0xFFFF; }
int ipc_acces(const struct ipc_perm *p, int voulu)
{
    if (!cur->euid) return 0;
    int bits = cur->euid == p->uid || cur->euid == p->cuid ? p->mode >> 6 : membre(p->gid) || membre(p->cgid) ? p->mode >> 3 : p->mode;
    return voulu & ~bits & 7 ? -EACCES : 0;
}
int ipc_maitre(const struct ipc_perm *p) { return !cur->euid || cur->euid == p->uid || cur->euid == p->cuid ? 0 : -EPERM; }
/* partie commune de msgget, semget et shmget : objet existant (*cree = 0) ou place neuve (*cree = 1) */
long ipc_obtient(void *base, u64 pas, key_t cle, int drapeaux, int *cree)
{
    *cree = 0;
    if (cle != IPC_PRIVATE) for (int i = 0; i < NIPC; i++) {
        struct objet *o = (struct objet *)((char *)base + i * pas);
        if (!o->pris || o->perm.__key != cle) continue;
        if ((drapeaux & IPC_CREAT) && (drapeaux & IPC_EXCL)) return -EEXIST;
        if (ipc_acces(&o->perm, (drapeaux >> 6 | drapeaux >> 3 | drapeaux) & 7)) return -EACCES;
        return ipc_ident(&o->perm, i);
    }
    if (cle != IPC_PRIVATE && !(drapeaux & IPC_CREAT)) return -ENOENT;
    for (int i = 0; i < NIPC; i++) {
        struct objet *o = (struct objet *)((char *)base + i * pas);
        if (o->pris) continue;
        o->perm.__key = cle; o->perm.uid = o->perm.cuid = cur->euid; o->perm.gid = o->perm.cgid = cur->egid;
        o->perm.mode = drapeaux & 0777;
        *cree = 1;
        return ipc_ident(&o->perm, i);
    }
    return -ENOSPC;
}
int ipc_change_perm(struct ipc_perm *p, const struct ipc_perm *n)
{
    if (n->uid == (uid_t)-1 || n->gid == (gid_t)-1) return -EINVAL;
    p->uid = n->uid; p->gid = n->gid; p->mode = n->mode & 0777;
    return 0;
}

long ipc_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx, e = c->r10;
    switch (c->rax) {
    case SYS_msgget: return sys_msgget((key_t)a, (int)b);
    case SYS_msgsnd: return sys_msgsnd((int)a, b, d, (int)e);
    case SYS_msgrcv: return sys_msgrcv((int)a, b, d, (long)e, (int)c->r8);
    case SYS_msgctl: return sys_msgctl((int)a, (int)b, d);
    case SYS_semget: return sys_semget((key_t)a, b, (int)d);
    case SYS_semop: return sys_semop((int)a, b, d);
    case SYS_semctl: return sys_semctl((int)a, (int)b, (int)d, e);
    case SYS_shmget: return sys_shmget((key_t)a, b, (int)d);
    case SYS_shmat: return sys_shmat((int)a, b, (int)d);
    case SYS_shmctl: return sys_shmctl((int)a, (int)b, d);
    case SYS_shmdt: return sys_shmdt(a);
    }
    return -ENOSYS;
}
