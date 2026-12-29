/* releve du compteur de programme, a la maniere de GNU Mach : a chaque tic
   passe en mode programme, l'adresse executee par une tache relevee est notee */
#include "k.h"
#include "mach/pc_sample.h"

static struct releve {
    int pid;                            /* 0 : place libre */
    u32 ecrits;                         /* releves depuis le debut */
    struct sampled_pc pcs[PC_SAMPLE_MAX];
} releves[PC_SAMPLE_TACHES];

static struct releve *trouve(int pid)
{
    for (int i = 0; i < PC_SAMPLE_TACHES; i++) if (releves[i].pid == pid) return &releves[i];
    return NULL;
}

/* appele par l'horloge quand le tic interrompt le programme courant */
void pc_releve(u64 rip)
{
    struct releve *r = cur ? trouve(cur->pid) : NULL;
    if (!r) return;
    struct sampled_pc *s = &r->pcs[r->ecrits++ % PC_SAMPLE_MAX];
    s->id = (u32)moi->tid;
    s->pc = rip;
}

void pc_releve_fin(int pid)
{
    struct releve *r = trouve(pid);
    if (r) r->pid = 0;
}

/* rend un code KERN_ */
long sys_pc_sample(u64 uarg)
{
    struct pc_appel a;
    if (copyin(&a, uarg, sizeof a)) return -EFAULT;
    int pid = a.pid ? a.pid : cur->pid;
    struct proc *p = NULL;
    for (int i = 0; i < NPROC; i++)
        if ((procs[i].etat == VIVANT || procs[i].etat == ARRETE) && procs[i].pid == pid) p = &procs[i];
    if (!p) return KERN_INVALID_ARGUMENT;
    if (cur->euid && cur->euid != p->uid) return KERN_INVALID_RIGHT;
    struct releve *r = trouve(pid);
    if (a.op == PC_OP_DEBUT) {
        u32 usec = 1000000 / HZ;
        if (a.tick_usec && copyout((u64)a.tick_usec, &usec, sizeof usec)) return -EFAULT;
        if (r) return KERN_SUCCESS;
        if (!(r = trouve(0))) return KERN_NO_SPACE;
        r->pid = pid;
        r->ecrits = 0;
        return KERN_SUCCESS;
    }
    if (!r) return KERN_FAILURE;
    if (a.op == PC_OP_FIN) { r->pid = 0; return KERN_SUCCESS; }
    if (a.op != PC_OP_LIT) return KERN_INVALID_ARGUMENT;
    u32 seq, max;
    if (copyin(&seq, (u64)a.seqno, 4) || copyin(&max, (u64)a.nombre, 4)) return -EFAULT;
    /* les releves trop anciens ont ete remplaces */
    if (r->ecrits - seq > PC_SAMPLE_MAX) seq = r->ecrits > PC_SAMPLE_MAX ? r->ecrits - PC_SAMPLE_MAX : 0;
    u32 n = 0;
    for (; n < max && seq != r->ecrits; n++, seq++)
        if (copyout((u64)(a.pcs + n), &r->pcs[seq % PC_SAMPLE_MAX], sizeof *a.pcs)) return -EFAULT;
    if (copyout((u64)a.seqno, &seq, 4) || copyout((u64)a.nombre, &n, 4)) return -EFAULT;
    return KERN_SUCCESS;
}
