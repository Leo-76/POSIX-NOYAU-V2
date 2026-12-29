/* les taches et leurs fils vus a la maniere de Mach : lecture seule */
#include "k.h"
#include "mach/vm.h"

static int permis(const struct proc *p) { return p == cur || !cur->euid || (cur->euid == p->uid && p->uid == p->euid); }
static int vivant(const struct proc *p) { return p->etat == VIVANT || p->etat == ARRETE; }

/* le processus que nomme une tache ; code : KERN_SUCCESS ou la raison du refus */
static struct proc *tache(mach_port_t t, long *code)
{
    *code = KERN_INVALID_ARGUMENT;
    struct proc *p = NULL;
    if (t == MACH_TASK_SOI) p = cur;
    else if (t & MACH_TASK_PID)
        for (int i = 0; i < NPROC && !p; i++)
            if (vivant(&procs[i]) && (u32)procs[i].pid == (t & ~MACH_TASK_PID)) p = &procs[i];
    if (!p) return NULL;
    if (!permis(p)) { *code = KERN_FAILURE; return NULL; }
    *code = KERN_SUCCESS;
    return p;
}
static time_value_t duree(u64 n) { return (time_value_t){ (int)(n / HZ), (int)(n % HZ) * (1000000 / HZ) }; }

static long info_tache(mach_port_t t, u64 adresse)
{
    long code;
    struct proc *p = tache(t, &code);
    if (!p) return code;
    struct task_basic_info b;
    memset(&b, 0, sizeof b);
    vm_tailles(p, &b.virtual_size, &b.resident_size);
    b.user_time = duree(p->utime);
    b.system_time = duree(p->stime);
    b.suspend_count = p->etat == ARRETE;
    for (int i = 0; i < NFIL; i++) b.thread_count += fils[i].etat != F_LIBRE && fils[i].p == p;
    return copyout(adresse, &b, sizeof b) ? -EFAULT : KERN_SUCCESS;
}
/* adresse : un struct liste_fils */
static long liste_fils(mach_port_t t, u64 adresse)
{
    long code;
    struct proc *p = tache(t, &code);
    if (!p) return code;
    u32 n = 0;
    for (int i = 0; i < NFIL; i++) if (fils[i].etat != F_LIBRE && fils[i].p == p) {
        u32 nom = MACH_THREAD_TID | (u32)fils[i].tid;
        if (copyout(adresse + (n + 1) * sizeof nom, &nom, sizeof nom)) return -EFAULT;
        n++;
    }
    return copyout(adresse, &n, sizeof n) ? -EFAULT : KERN_SUCCESS;
}
static long info_fil(mach_port_t t, u64 adresse)
{
    if (!(t & MACH_THREAD_TID)) return KERN_INVALID_ARGUMENT;
    for (int i = 0; i < NFIL; i++) {
        struct fil *f = &fils[i];
        if (f->etat == F_LIBRE || (u32)f->tid != (t & ~MACH_THREAD_TID) || !vivant(f->p)) continue;
        if (!permis(f->p)) return KERN_FAILURE;
        struct thread_basic_info b;
        b.cpu_time = duree(f->temps);
        b.policy = f->politique;
        b.priority = f->prio;
        b.run_state = f->p->etat == ARRETE ? TH_STATE_STOPPED : f->etat == F_PRET ? TH_STATE_RUNNING : TH_STATE_WAITING;
        b.thread_id = f->tid;
        return copyout(adresse, &b, sizeof b) ? -EFAULT : KERN_SUCCESS;
    }
    return KERN_INVALID_ARGUMENT;
}
static long region(mach_port_t t, u64 uarg)
{
    long code;
    struct proc *p = tache(t, &code);
    if (!p) return code;
    struct region_appel a;
    if (copyin(&a, uarg, sizeof a)) return -EFAULT;
    if (!vm_region_suivante(p, &a)) return KERN_INVALID_ADDRESS;
    return copyout(uarg, &a, sizeof a) ? -EFAULT : KERN_SUCCESS;
}

/* rend un code KERN_ */
long sys_mach_task(int op, u32 nom, u64 adresse)
{
    if (op == TACHE_INFO) return info_tache(nom, adresse);
    if (op == TACHE_FILS) return liste_fils(nom, adresse);
    if (op == FIL_INFO) return info_fil(nom, adresse);
    if (op == TACHE_REGION) return region(nom, adresse);
    return KERN_INVALID_ARGUMENT;
}
