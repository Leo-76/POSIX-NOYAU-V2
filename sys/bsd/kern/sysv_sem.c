/* IPC System V : ensembles de semaphores */
#include "sysv.h"

#define NSEMS 32                /* semaphores par ensemble */
#define NUNDO 128

static struct ensemble { struct objet o; struct semid_ds d; u16 val[NSEMS]; int pid[NSEMS]; } ensembles[NIPC];
static struct annule { int pid, id, num, adj; } annules[NUNDO];

/* oublie les annulations d'un semaphore (num < 0 : de tout l'ensemble) */
static void annules_oublie(int id, int num)
{
    for (int i = 0; i < NUNDO; i++) if (annules[i].pid && annules[i].id == id && (num < 0 || annules[i].num == num)) annules[i].pid = 0;
}
static struct annule *annule_de(int pid, int id, int num)
{
    struct annule *libre = NULL;
    for (int i = 0; i < NUNDO; i++) {
        if (annules[i].pid == pid && annules[i].id == id && annules[i].num == num) return &annules[i];
        if (!annules[i].pid && !libre) libre = &annules[i];
    }
    return libre;
}
static int attendent(int id, int num, int zero)
{
    int n = 0;
    for (int i = 0; i < NFIL; i++) n += fils[i].etat != F_LIBRE && fils[i].sem == id + 1 && fils[i].sem_num == num && fils[i].sem_zero == zero;
    return n;
}
long sys_semget(key_t cle, u64 nsems, int drapeaux)
{
    int cree; long r;
    if ((int)nsems < 0 || nsems > NSEMS) return -EINVAL;
    if ((r = ipc_obtient(ensembles, sizeof *ensembles, cle, drapeaux, &cree)) < 0) return r;
    if (cree) {
        struct ensemble *s = &ensembles[r % NIPC];
        if (!nsems) return -EINVAL;
        memset(&s->d, 0, sizeof s->d); memset(s->val, 0, sizeof s->val); memset(s->pid, 0, sizeof s->pid);
        s->d.sem_nsems = nsems; s->d.sem_ctime = maintenant();
        s->o.pris = 1;
    } else if (nsems > ensembles[r % NIPC].d.sem_nsems) return -EINVAL;
    return r;
}
long sys_semctl(int id, int num, int cmd, u64 arg)
{
    struct ensemble *s;
    if (cmd == IPC_STAT_INDEX) {
        if (id < 0 || id >= NIPC) return -EINVAL;
        s = &ensembles[id];
        if (!s->o.pris) return -ENOENT;
        s->d.sem_perm = s->o.perm;
        return copyout(arg, &s->d, sizeof s->d) ? -EFAULT : ipc_ident(&s->o.perm, id);
    }
    if (!(s = ipc_trouve(ensembles, sizeof *ensembles, id))) return -EINVAL;
    int n = (int)s->d.sem_nsems;
    switch (cmd) {
    case IPC_STAT:
        if (ipc_acces(&s->o.perm, 4)) return -EACCES;
        s->d.sem_perm = s->o.perm;
        return copyout(arg, &s->d, sizeof s->d);
    case IPC_SET: {
        struct semid_ds d;
        if (ipc_maitre(&s->o.perm)) return -EPERM;
        if (copyin(&d, arg, sizeof d)) return -EFAULT;
        if (ipc_change_perm(&s->o.perm, &d.sem_perm)) return -EINVAL;
        s->d.sem_ctime = maintenant();
        return 0;
    }
    case IPC_RMID:
        if (ipc_maitre(&s->o.perm)) return -EPERM;
        annules_oublie(id, -1);
        ipc_libere(&s->o);
        reveiller(s);
        return 0;
    case GETALL:
        if (ipc_acces(&s->o.perm, 4)) return -EACCES;
        return copyout(arg, s->val, n * sizeof *s->val);
    case SETALL: {
        u16 v[NSEMS];
        if (ipc_acces(&s->o.perm, 2)) return -EACCES;
        if (copyin(v, arg, n * sizeof *v)) return -EFAULT;
        for (int i = 0; i < n; i++) if (v[i] > SEMVMX) return -ERANGE;
        memcpy(s->val, v, n * sizeof *v);
        annules_oublie(id, -1);
        s->d.sem_ctime = maintenant();
        reveiller(s);
        return 0;
    }
    }
    if (num < 0 || num >= n) return -EINVAL;
    switch (cmd) {
    case GETVAL: case GETPID: case GETNCNT: case GETZCNT:
        if (ipc_acces(&s->o.perm, 4)) return -EACCES;
        return cmd == GETVAL ? s->val[num] : cmd == GETPID ? s->pid[num] : attendent(id, num, cmd == GETZCNT);
    case SETVAL:
        if (ipc_acces(&s->o.perm, 2)) return -EACCES;
        if ((int)arg < 0 || (int)arg > SEMVMX) return -ERANGE;
        s->val[num] = (u16)arg; s->pid[num] = cur->pid;
        annules_oublie(id, num);
        s->d.sem_ctime = maintenant();
        reveiller(s);
        return 0;
    }
    return -EINVAL;
}
long sys_semop(int id, u64 u, u64 nops)
{
    struct sembuf op[SEMOPM];
    if (!nops) return -EINVAL;
    if (nops > SEMOPM) return -E2BIG;
    if (copyin(op, u, nops * sizeof *op)) return -EFAULT;
    for (;;) {
        struct ensemble *s = ipc_trouve(ensembles, sizeof *ensembles, id);
        if (!s) return -EINVAL;
        int change = 0;
        for (u64 i = 0; i < nops; i++) { if (op[i].sem_num >= s->d.sem_nsems) return -EFBIG; change |= op[i].sem_op != 0; }
        if (ipc_acces(&s->o.perm, change ? 2 : 4)) return -EACCES;
        /* essai a blanc : tout ou rien */
        long val[NSEMS];
        for (int i = 0; i < NSEMS; i++) val[i] = s->val[i];
        u64 bloque = nops;
        for (u64 i = 0; i < nops; i++) {
            long v = val[op[i].sem_num] + op[i].sem_op;
            if (op[i].sem_op ? v < 0 : v != 0) { bloque = i; break; }
            if (v > SEMVMX) return -ERANGE;
            val[op[i].sem_num] = v;
        }
        if (bloque == nops) {
            /* les annulations sont reservees avant de toucher aux valeurs */
            struct annule avant[NUNDO];
            memcpy(avant, annules, sizeof avant);
            for (u64 i = 0; i < nops; i++) if ((op[i].sem_flg & SEM_UNDO) && op[i].sem_op) {
                struct annule *a = annule_de(cur->pid, id, op[i].sem_num);
                int adj = (a && a->pid ? a->adj : 0) - op[i].sem_op;
                if (!a || adj > SEMVMX || adj < -SEMVMX) { memcpy(annules, avant, sizeof avant); return a ? -ERANGE : -ENOSPC; }
                *a = (struct annule){ cur->pid, id, op[i].sem_num, adj };
            }
            for (u64 i = 0; i < nops; i++) { s->val[op[i].sem_num] = (u16)val[op[i].sem_num]; s->pid[op[i].sem_num] = cur->pid; }
            s->d.sem_otime = maintenant();
            if (change) reveiller(s);
            return 0;
        }
        if (op[bloque].sem_flg & IPC_NOWAIT) return -EAGAIN;
        moi->sem = id + 1; moi->sem_num = op[bloque].sem_num; moi->sem_zero = !op[bloque].sem_op;
        int coupe = dormir(s);
        moi->sem = 0;
        if (coupe) return -EINTR;
        if (!ipc_trouve(ensembles, sizeof *ensembles, id)) return -EIDRM;
    }
}
/* a la fin d'un processus : ses operations SEM_UNDO sont annulees */
void ipc_fin(int pid)
{
    for (int i = 0; i < NUNDO; i++) if (annules[i].pid == pid) {
        struct ensemble *s = ipc_trouve(ensembles, sizeof *ensembles, annules[i].id);
        annules[i].pid = 0;
        if (!s) continue;
        int num = annules[i].num, v = s->val[num] + annules[i].adj;
        s->val[num] = v < 0 ? 0 : v > SEMVMX ? SEMVMX : v;
        s->pid[num] = pid;
        s->d.sem_otime = maintenant();
        reveiller(s);
    }
}
