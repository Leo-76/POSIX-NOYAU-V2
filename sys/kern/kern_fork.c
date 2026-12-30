/* rfork, a la maniere de BSD : un fork dont on choisit ce que le fils recoit.
   La table des descripteurs ne se partage pas (RFFDG ou RFCFDG sont exiges avec
   RFPROC) et la memoire non plus (pas de RFMEM). */
#include "k.h"
#include "sys/unistd.h"

long sys_rfork(int drapeaux)
{
    if (drapeaux & ~(RFPROC | RFFDG | RFCFDG | RFNOWAIT)) return -EINVAL;
    if ((drapeaux & RFFDG) && (drapeaux & RFCFDG)) return -EINVAL;
    if (!(drapeaux & RFPROC)) {
        /* sur le processus courant : seule la table des descripteurs se vide */
        if (drapeaux & RFNOWAIT) return -EINVAL;
        if (drapeaux & RFCFDG) for (int i = 0; i < OPEN_MAX; i++) if (cur->fd[i]) sys_close(i);
        return 0;
    }
    if (!(drapeaux & (RFFDG | RFCFDG))) return -EINVAL;
    int pid = sys_fork();
    if (pid < 0) return pid;
    struct proc *p = NULL;
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pid == pid) p = &procs[i];
    if (!p) return pid;
    if (drapeaux & RFCFDG) {
        /* les references viennent d'etre prises par fork : le pere garde les siennes */
        for (int i = 0; i < OPEN_MAX; i++) if (p->fd[i]) p->fd[i]->refs--, p->fd[i] = NULL;
        p->cloexec = 0;
    }
    /* detache : adopte tout de suite, le pere n'a ni SIGCHLD ni wait a faire */
    if (drapeaux & RFNOWAIT) p->ppid = faucheur_de(cur)->pid;
    return pid;
}

int sys_fork(void)
{
    struct proc *p = proc_alloue();
    if (!p) return -EAGAIN;
    struct fil *f = fil_alloue(p);
    if (f) p->pml4 = vm_nouveau();
    if (!f || !p->pml4 || vm_copie(p->pml4, cur->pml4)) {
        int r = f ? -ENOMEM : -EAGAIN;
        if (p->pml4) vm_detruit(p->pml4);
        if (f) f->etat = F_LIBRE;
        p->etat = LIBRE; return r;
    }
    *f->tf = *moi->tf; f->tf->rax = 0;
    fpu_garde(f->fpu);                  /* le fils herite l'etat flottant */
    f->tid = p->pid;
    p->ppid = cur->pid; p->pgid = cur->pgid; p->sid = cur->sid;
    for (int i = 0; i < OPEN_MAX; i++) if ((p->fd[i] = cur->fd[i])) p->fd[i]->refs++;
    p->cloexec = cur->cloexec; p->cwd = iget(cur->cwd); p->prac = cur->prac ? iget(cur->prac) : NULL; p->umask = cur->umask;
    p->debut = tics; p->nice = cur->nice; p->lim_fichier = cur->lim_fichier; p->lim_fichier_max = cur->lim_fichier_max;
    memcpy(p->lim, cur->lim, sizeof p->lim);
    memcpy(p->nom, cur->nom, sizeof p->nom);
    memcpy(p->login, cur->login, sizeof p->login);
    p->trace = cur->trace ? iget(cur->trace) : NULL;
    ktrace_herite(p);
    p->sugid = cur->sugid; p->sans_trace = cur->sans_trace; p->sans_privilege = cur->sans_privilege;
    p->uid = cur->uid; p->euid = cur->euid; p->suid = cur->suid;
    p->gid = cur->gid; p->egid = cur->egid; p->sgid = cur->sgid;
    memcpy(p->groupes, cur->groupes, sizeof p->groupes); p->ngroupes = cur->ngroupes;
    p->brk = cur->brk; p->brk_debut = cur->brk_debut;
    regions_copie(p, cur);
    memcpy(p->act, cur->act, sizeof p->act);
    f->bloques = moi->bloques;          /* les signaux en attente et l'alarme ne sont pas herites */
    f->pile_sig = moi->pile_sig; f->politique = moi->politique; f->prio = moi->prio; f->fsbase = moi->fsbase;
    f->etat = F_PRET;
    return p->pid;
}

long fork_appel(struct cadre *c)
{
    u64 a = c->rdi;
    switch (c->rax) {
    case SYS_fork: return sys_fork();
    case SYS_rfork: return sys_rfork((int)a);
    }
    return -ENOSYS;
}
