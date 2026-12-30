/* fin d'un processus et attente des fils : exit, wait4, waitid */
#include "k.h"

static void previent_orphelins(int pgid)
{
    int arrete = 0;
    for (int i = 0; i < NPROC; i++) arrete |= procs[i].etat == ARRETE && procs[i].pgid == pgid;
    if (arrete && groupe_orphelin(pgid, cur)) { signal_groupe(pgid, SIGHUP); signal_groupe(pgid, SIGCONT); }
}
static void libere(struct proc *p) { p->etat = LIBRE; p->pid = p->pgid = p->sid = 0; }
void proc_exit(int statut)
{
    if (cur->pid == 1) { kprintf("[noyau] init s'est termine (statut %d)\n", statut); panique("init mort"); }
    autres_fils_tues();
    compta_note(statut);
    prof_fin();
    robuste_libere(moi);
    ipc_fin(cur->pid);
    ipc_port_fin(cur->pid);
    semaphore_fin(cur->pid);
    pc_releve_fin(cur->pid);
    if (moi->tenu) { struct file *t = moi->tenu; moi->tenu = NULL; file_ferme(t); }
    for (int i = 0; i < OPEN_MAX; i++) if (cur->fd[i]) { file_ferme(cur->fd[i]); cur->fd[i] = NULL; }
    shm_detache_tout(cur);
    regions_libere(cur);
    iput(cur->cwd); cur->cwd = NULL;
    if (cur->prac) iput(cur->prac), cur->prac = NULL;
    trace_arrete(cur);
    ktrace_arrete(cur);
    if (cur->sid == cur->pid) tty_fin_session(cur->sid);
    vm_noyau(); vm_detruit(cur->pml4); cur->pml4 = NULL;
    struct proc *pere = NULL, *adopte = faucheur_de(cur);
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pid == cur->ppid) pere = &procs[i];
    /* les orphelins sont adoptes par le faucheur le plus proche (procctl), init a defaut */
    int oubli = adopte->pid != 1 && (adopte->act[SIGCHLD].sa_handler == SIG_IGN || (adopte->act[SIGCHLD].sa_flags & SA_NOCLDWAIT));
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].ppid == cur->pid) {
        procs[i].ppid = adopte->pid;
        if (procs[i].pdeathsig && procs[i].etat != ZOMBIE) signal_envoie(&procs[i], procs[i].pdeathsig);
        if (procs[i].suivi) procs[i].suivi = 0, signal_envoie(&procs[i], SIGKILL);
        if (procs[i].etat == ZOMBIE) {
            signal_envoie(adopte, SIGCHLD); reveiller(adopte);
            if (oubli) { libere(&procs[i]); continue; }
        } else if (procs[i].sig_pere) signal_envoie(&procs[i], procs[i].sig_pere);
        if (procs[i].pgid != cur->pgid) previent_orphelins(procs[i].pgid);
    }
    previent_orphelins(cur->pgid);
    cur->statut = statut; cur->etat = ZOMBIE;
    if (pere) {
        int oublie = pere->act[SIGCHLD].sa_handler == SIG_IGN || (pere->act[SIGCHLD].sa_flags & SA_NOCLDWAIT);
        if (statut & 0x7f) signal_fils(pere, cur, CLD_KILLED, statut & 0x7f);
        else signal_fils(pere, cur, CLD_EXITED, statut >> 8);
        reveiller(pere);
        if (oublie) libere(cur);        /* pas de zombie si le pere ignore SIGCHLD */
    }
    moi->etat = F_LIBRE;               /* sa pile noyau sert encore jusqu'au changement de contexte */
    sched();
    panique("un zombie s'est reveille");
}
/* cherche (et attend) un fils dont l'etat change : genre P_ALL, P_PID ou P_PGID.
   Rend 1 avec le fils et le genre de changement (CLD_*), 0 pour WNOHANG, ou une erreur. */
static long attend(int genre, int id, int options, struct proc **res, int *quoi)
{
    int interrompu = 0;
    for (;;) {
        int enfants = 0;
        for (int i = 0; i < NPROC; i++) {
            struct proc *p = &procs[i];
            if (p->etat == LIBRE || p->ppid != cur->pid) continue;
            if (genre == P_PID && p->pid != id) continue;
            if (genre == P_PGID && p->pgid != id) continue;
            enfants++;
            if (p->etat == ZOMBIE) {
                if (!(options & WEXITED)) continue;
                *quoi = p->statut & 0x7f ? CLD_KILLED : CLD_EXITED;
            } else if (p->etat == ARRETE && (options & WSTOPPED) && !p->arret_signale) *quoi = CLD_STOPPED;
            else if (p->continue_signale && (options & WCONTINUED)) *quoi = CLD_CONTINUED;
            else continue;
            *res = p;
            return 1;
        }
        if (!enfants) return -ECHILD;
        if (options & WNOHANG) return 0;
        /* un fils devenu pret pendant le meme reveil passe avant l'interruption */
        if (interrompu) return -ERESTART;
        interrompu = dormir(cur);
    }
}
/* le changement rapporte est consomme ; un fils termine est recolte */
static void consomme(struct proc *p, int quoi)
{
    if (quoi == CLD_STOPPED) p->arret_signale = 1;
    else if (quoi == CLD_CONTINUED) p->continue_signale = 0;
    else {
        cur->cutime += p->utime + p->cutime; cur->cstime += p->stime + p->cstime;
        libere(p);
    }
}
long sys_wait4(int pid, u64 ustat, int options)
{
    if (ustat && !user_ok(ustat, 4, 1)) return -EFAULT;
    int genre = pid > 0 ? P_PID : pid == -1 ? P_ALL : P_PGID, quoi;
    struct proc *p;
    long r = attend(genre, pid > 0 ? pid : pid == 0 ? cur->pgid : -pid, options | WEXITED, &p, &quoi);
    if (r <= 0) return r;
    int id = p->pid, st = quoi == CLD_STOPPED ? 0x7f | (p->sig_arret << 8) : quoi == CLD_CONTINUED ? 0xffff : p->statut;
    consomme(p, quoi);
    if (ustat && copyout(ustat, &st, 4)) return -EFAULT;
    return id;
}
long sys_waitid(int genre, int id, u64 uinfo, int options)
{
    if (genre < P_ALL || genre > P_PGID || (options & ~(WNOHANG | WSTOPPED | WEXITED | WCONTINUED | WNOWAIT))
        || !(options & (WSTOPPED | WEXITED | WCONTINUED))) return -EINVAL;
    if ((genre == P_PID && id <= 0) || (genre == P_PGID && id < 0)) return -EINVAL;
    if (genre == P_PGID && !id) id = cur->pgid;
    if (uinfo && !user_ok(uinfo, sizeof(siginfo_t), 1)) return -EFAULT;
    struct proc *p; int quoi;
    long r = attend(genre, id, options, &p, &quoi);
    if (r < 0) return r;
    siginfo_t i; memset(&i, 0, sizeof i);
    if (r) {
        i.si_signo = SIGCHLD; i.si_code = quoi; i.si_pid = p->pid; i.si_uid = p->uid;
        i.si_status = quoi == CLD_STOPPED ? p->sig_arret : quoi == CLD_CONTINUED ? SIGCONT
                    : quoi == CLD_KILLED ? p->statut & 0x7f : p->statut >> 8;
        if (!(options & WNOWAIT)) consomme(p, quoi);
    }
    return uinfo && copyout(uinfo, &i, sizeof i) ? -EFAULT : 0;
}

long exit_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    switch (c->rax) {
    case SYS_exit: proc_exit((int)(a & 255) << 8);
    case SYS_wait4: return sys_wait4((int)a, b, (int)d);
    case SYS_waitid: return sys_waitid((int)a, (int)b, d, (int)c->r10);
    }
    return -ENOSYS;
}
