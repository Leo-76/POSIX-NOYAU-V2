/* appels des signaux ; leur mecanisme (envoi, livraison) est dans sys/kern/signal */
#include "k.h"
#include "kern_time.h"



static int permis(struct proc *p, int s)
{
    return cur->euid == 0 || cur->uid == p->uid || cur->euid == p->uid || cur->uid == p->suid || cur->euid == p->suid
        || (s == SIGCONT && p->sid == cur->sid);
}
long sys_kill(int pid, int s)
{
    if (s < 0 || s >= NSIG) return -EINVAL;
    int vus = 0, envoyes = 0;
    for (int i = 0; i < NPROC; i++) {
        struct proc *p = &procs[i];
        if (p->etat == LIBRE) continue;
        if (pid > 0 ? p->pid != pid : pid == 0 ? p->pgid != cur->pgid : pid == -1 ? (p->pid == 1 || p == cur) : p->pgid != -pid)
            continue;
        vus++;
        if (!permis(p, s)) continue;
        envoyes++;
        if (s) signal_envoie(p, s);
    }
    return !vus ? -ESRCH : !envoyes ? -EPERM : 0;
}

long sig_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    switch (c->rax) {
    case SYS_sigaction: {
        int s = (int)a; struct sigaction n;
        if (s < 1 || s >= NSIG) return -EINVAL;
        if (b) {
            if (s == SIGKILL || s == SIGSTOP) return -EINVAL;
            if (copyin(&n, b, sizeof n)) return -EFAULT;
        }
        if (d && copyout(d, &cur->act[s], sizeof n)) return -EFAULT;
        if (b) {
            cur->act[s] = n;
            if (n.sa_handler == SIG_IGN || (n.sa_handler == SIG_DFL && (s == SIGCHLD || s == SIGCONT))) signal_purge(cur, s);
        }
        return 0;
    }
    case SYS_sigprocmask: {
        u64 set = 0, old = moi->bloques;
        if (b && copyin(&set, b, 8)) return -EFAULT;
        if (d && copyout(d, &old, 8)) return -EFAULT;
        if (b) {
            if (a == SIG_BLOCK) moi->bloques |= set;
            else if (a == SIG_UNBLOCK) moi->bloques &= ~set;
            else if (a == SIG_SETMASK) moi->bloques = set;
            else return -EINVAL;
            moi->bloques &= ~(BIT(SIGKILL) | BIT(SIGSTOP));
        }
        return 0;
    }
    case SYS_sigpending: { u64 s = (moi->pending | cur->pending) & moi->bloques; return copyout(a, &s, 8); }
    case SYS_sigsuspend: {
        u64 m;
        if (copyin(&m, a, 8)) return -EFAULT;
        moi->masque_sauve = moi->bloques; moi->a_masque_sauve = 1;
        moi->bloques = m & ~(BIT(SIGKILL) | BIT(SIGSTOP));
        while (!dormir(&moi->pending)) { }
        return -EINTR;
    }
    case SYS_pause: while (!dormir(&moi->pending)) { } return -EINTR;
    case SYS_kill: return sys_kill((int)a, (int)b);
    case SYS_sigaltstack: {
        stack_t nouvelle, avant = moi->pile_sig;
        u64 sp = moi->tf->rsp, base = (u64)avant.ss_sp;
        int dessus = !(avant.ss_flags & SS_DISABLE) && avant.ss_size && sp > base && sp <= base + avant.ss_size;
        if (!avant.ss_size) avant.ss_flags = SS_DISABLE;
        if (dessus) avant.ss_flags = SS_ONSTACK;
        if (a) {
            if (copyin(&nouvelle, a, sizeof nouvelle)) return -EFAULT;
            if (dessus) return -EPERM;
            if (nouvelle.ss_flags & ~SS_DISABLE) return -EINVAL;
            if (!(nouvelle.ss_flags & SS_DISABLE) && nouvelle.ss_size < MINSIGSTKSZ) return -ENOMEM;
            if (nouvelle.ss_flags & SS_DISABLE) memset(&nouvelle, 0, sizeof nouvelle), nouvelle.ss_flags = SS_DISABLE;
            moi->pile_sig = nouvelle;
        }
        return b ? copyout(b, &avant, sizeof avant) : 0;
    }
    case SYS_sigtimedwait: {
        u64 set, fin = 0; struct timespec t = { 0, 0 };
        if (copyin(&set, a, 8)) return -EFAULT;
        set &= ~(BIT(SIGKILL) | BIT(SIGSTOP));
        if (d) {
            if (copyin(&t, d, sizeof t)) return -EFAULT;
            if (!delai_valide(&t)) return -EINVAL;
            fin = tics + en_tics(&t);
        }
        for (;;) {
            u64 la = (moi->pending | cur->pending) & set;
            if (la) {
                siginfo_t i; int s = signal_prend(moi, __builtin_ctzl(la) + 1, &i);
                moi->attendu = 0;
                if (b && copyout(b, &i, sizeof i)) return -EFAULT;
                return s;
            }
            if (d && tics >= fin) { moi->attendu = 0; return -EAGAIN; }
            moi->attendu = set; moi->reveil = fin;
            int coupe = dormir(&moi->reveil);
            moi->reveil = 0;
            if (coupe && !((moi->pending | cur->pending) & set)) { moi->attendu = 0; return -EINTR; }
        }
    }
    case SYS_sigqueue: {
        siginfo_t i;
        if (b >= NSIG) return -EINVAL;
        if (copyin(&i, d, sizeof i)) return -EFAULT;
        struct proc *p = cherche(a);
        if (!a || !p) return -ESRCH;
        if (cur->euid && cur->uid != p->uid && cur->euid != p->uid && cur->uid != p->suid) return -EPERM;
        i.si_signo = (int)b; if (i.si_code != SI_MESGQ && i.si_code != SI_ASYNCIO) i.si_code = SI_QUEUE; i.si_pid = cur->pid; i.si_uid = cur->uid;
        return b ? signal_info(p, (int)b, &i) : 0;
    }
    }
    return -ENOSYS;
}
