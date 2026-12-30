/* ordonnancement : politiques, priorites et cession du processeur */
#include "k.h"
#include "kern_time.h"

/* le fil qui represente un processus pour l'ordonnancement : le premier, sinon un autre */
static struct fil *chef(struct proc *p)
{
    struct fil *c = &fils[0];
    for (int i = 0; i < NFIL; i++) if (fils[i].etat != F_LIBRE && fils[i].p == p) { c = &fils[i]; if (c->tid == p->pid) break; }
    return c;
}
static long regle(u64 pid, int politique, int prio, int change_politique)
{
    struct proc *p = NULL;
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pid == (pid ? (int)pid : cur->pid)) p = &procs[i];
    if (!p) return -ESRCH;
    if (!change_politique) politique = chef(p)->politique;
    if (politique < SCHED_OTHER || politique > SCHED_RR) return -EINVAL;
    if (politique == SCHED_OTHER ? prio != 0 : prio < 1 || prio > 99) return -EINVAL;
    if (cur->euid && (cur->euid != p->uid && cur->euid != p->euid)) return -EPERM;
    if (cur->euid && politique != SCHED_OTHER) return -EPERM;
    int avant = chef(p)->politique;
    for (int i = 0; i < NFIL; i++) if (fils[i].etat != F_LIBRE && fils[i].p == p) fils[i].politique = politique, fils[i].prio = prio;
    return change_politique ? avant : 0;
}

struct proc *cherche(u64 pid)
{
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pid == (pid ? (int)pid : cur->pid)) return &procs[i];
    return NULL;
}

long sched_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    u64 n = c->rax;
    switch (c->rax) {
    case SYS_sched_yield: yield(); return 0;
    case SYS_sched_get_priority_max: case SYS_sched_get_priority_min:
        if (a > SCHED_RR) return -EINVAL;
        return a == SCHED_OTHER ? 0 : n == SYS_sched_get_priority_max ? 99 : 1;
    case SYS_sched_getscheduler: { struct proc *p = cherche(a); return p ? chef(p)->politique : -ESRCH; }
    case SYS_sched_getparam: {
        struct proc *p = cherche(a);
        if (!p) return -ESRCH;
        struct sched_param s = { chef(p)->prio };
        return copyout(b, &s, sizeof s);
    }
    case SYS_sched_setparam: case SYS_sched_setscheduler: {
        struct sched_param s; int pose = n == SYS_sched_setscheduler;
        if (copyin(&s, pose ? d : b, sizeof s)) return -EFAULT;
        long r = regle(a, pose ? (int)b : 0, s.sched_priority, pose);
        if (r >= 0) yield();
        return r;
    }
    case SYS_sched_rr_get_interval: {
        if (!cherche(a)) return -ESRCH;
        struct timespec t = en_temps(1);
        return copyout(b, &t, sizeof t);
    }
    }
    return -ENOSYS;
}
