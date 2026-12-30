/* procctl, a la maniere de BSD : faucheur d'orphelins, signal a la mort du
   pere, interdiction de la trace et des nouveaux privileges */
#include "k.h"
#include "sys/procctl.h"

static struct proc *par_pid(int pid)
{
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pid == pid) return &procs[i];
    return NULL;
}

/* le plus proche ancetre de p qui adopte les orphelins ; init a defaut */
struct proc *faucheur_de(struct proc *p)
{
    struct proc *a = par_pid(p->ppid);
    for (int i = 0; a && i < NPROC; i++, a = par_pid(a->ppid))
        if (a->faucheur || a->pid == 1) return a;
    return par_pid(1);
}

static int descend_de(struct proc *p, struct proc *r)
{
    for (int i = 0; p && i < NPROC; i++) {
        if (p->ppid == r->pid) return 1;
        p = par_pid(p->ppid);
    }
    return 0;
}

static long etat_faucheur(struct proc *p, u64 data)
{
    struct procctl_reaper_status s;
    memset(&s, 0, sizeof s);
    struct proc *r = p->faucheur || p->pid == 1 ? p : faucheur_de(p);
    s.rs_reaper = r->pid;
    s.rs_flags = (p == r ? REAPER_STATUS_OWNED : 0) | (r->pid == 1 ? REAPER_STATUS_REALINIT : 0);
    for (int i = 0; i < NPROC; i++) {
        struct proc *q = &procs[i];
        if (q->etat == LIBRE || q == r) continue;
        if (q->ppid == r->pid) s.rs_children++;
        if (faucheur_de(q) == r) s.rs_descendants++;
    }
    return copyout(data, &s, sizeof s) ? -EFAULT : 0;
}

static long tue_descendants(struct proc *r, u64 data)
{
    struct procctl_reaper_kill k;
    if (copyin(&k, data, sizeof k)) return -EFAULT;
    if (k.rk_sig <= 0 || k.rk_sig >= NSIG || (k.rk_flags & ~REAPER_KILL_CHILDREN)) return -EINVAL;
    if (r != cur && !r->faucheur) return -EINVAL;
    k.rk_killed = 0;
    k.rk_fpid = -1;
    /* la liste d'abord : un envoi ne doit pas changer qui descend de qui */
    int cibles[NPROC], n = 0;
    for (int i = 0; i < NPROC; i++) {
        struct proc *q = &procs[i];
        if (q->etat == LIBRE || q->etat == ZOMBIE || q == cur || q->pid == 1) continue;
        if (k.rk_flags & REAPER_KILL_CHILDREN ? q->ppid == r->pid : descend_de(q, r)) cibles[n++] = q->pid;
    }
    for (int i = 0; i < n; i++) {
        if (!sys_kill(cibles[i], k.rk_sig)) k.rk_killed++;
        else if (k.rk_fpid < 0) k.rk_fpid = cibles[i];
    }
    if (copyout(data, &k, sizeof k)) return -EFAULT;
    return n ? 0 : -ESRCH;
}

long sys_procctl(int id, int cmd, u64 data)
{
    if (id < 0) return -EINVAL;
    struct proc *p = id ? par_pid(id) : cur;
    if (!p || p->etat == ZOMBIE) return -ESRCH;
    if (p != cur && cur->euid && (cur->euid != p->uid || p->sugid)) return -EPERM;
    int v;
    switch (cmd) {
    case PROC_REAP_ACQUIRE:
        if (p != cur) return -EPERM;
        if (p->faucheur || p->pid == 1) return -EBUSY;
        p->faucheur = 1;
        return 0;
    case PROC_REAP_RELEASE:
        if (p != cur) return -EPERM;
        if (!p->faucheur) return -EINVAL;
        p->faucheur = 0;
        return 0;
    case PROC_REAP_STATUS: return etat_faucheur(p, data);
    case PROC_REAP_KILL: return tue_descendants(p, data);
    case PROC_TRACE_CTL:
        if (copyin(&v, data, 4)) return -EFAULT;
        if (v == PROC_TRACE_CTL_ENABLE) {
            if (p != cur) return -EPERM;
            p->sans_trace = 0;
            return 0;
        }
        if (v != PROC_TRACE_CTL_DISABLE && v != PROC_TRACE_CTL_DISABLE_EXEC) return -EINVAL;
        if (p->suivi || p->ktr) return -EBUSY;
        p->sans_trace = v == PROC_TRACE_CTL_DISABLE_EXEC ? 2 : 1;
        return 0;
    case PROC_TRACE_STATUS:
        v = p->sans_trace ? -1 : p->suivi ? p->ppid : 0;
        return copyout(data, &v, 4) ? -EFAULT : 0;
    case PROC_PDEATHSIG_CTL:
        if (p != cur) return -EPERM;
        if (copyin(&v, data, 4)) return -EFAULT;
        if (v < 0 || v >= NSIG) return -EINVAL;
        p->sig_pere = v;
        return 0;
    case PROC_PDEATHSIG_STATUS:
        v = p->sig_pere;
        return copyout(data, &v, 4) ? -EFAULT : 0;
    case PROC_NO_NEW_PRIVS_CTL:
        if (copyin(&v, data, 4)) return -EFAULT;
        if (v != PROC_NO_NEW_PRIVS_ENABLE) return -EINVAL;
        p->sans_privilege = 1;
        return 0;
    case PROC_NO_NEW_PRIVS_STATUS:
        v = p->sans_privilege ? PROC_NO_NEW_PRIVS_ENABLE : PROC_NO_NEW_PRIVS_DISABLE;
        return copyout(data, &v, 4) ? -EFAULT : 0;
    }
    return -EINVAL;
}
