static struct fil *cherche(u64 tid)
{
    for (int i = 0; i < NFIL; i++) if (fils[i].etat != F_LIBRE && fils[i].p == cur && fils[i].tid == (int)tid) return &fils[i];
    return NULL;
}
/* le futex est designe par son adresse physique : il marche aussi en memoire partagee */
static long futex(u64 adr, u64 op, u64 val, u64 udelai)
{
    if (adr % 4 || !user_ok(adr, 4, 0)) return -EFAULT;
    vm_epingle(cur->pml4, adr);
    void *canal = (void *)vm_phys(cur->pml4, adr, 0);
    if (op == FUTEX_WAKE) return reveiller_n(canal, val > NFIL ? NFIL : (int)val);
    int relance = (op & FUTEX_RELANCE) && !udelai;
    if ((op & ~FUTEX_RELANCE) != FUTEX_WAIT) return -EINVAL;
    u64 fin = 0;
    if (udelai) {
        struct timespec t;
        if (copyin(&t, udelai, sizeof t)) return -EFAULT;
        if (t.tv_nsec < 0 || t.tv_nsec >= 1000000000 || t.tv_sec < 0) return -EINVAL;
        fin = tics + t.tv_sec * HZ + (t.tv_nsec + 1000000000 / HZ - 1) / (1000000000 / HZ);
    }
    if (*(volatile u32 *)adr != (u32)val) return -EAGAIN;
    if (udelai && tics >= fin) return -ETIMEDOUT;
    moi->reveil = fin;
    int coupe = dormir(canal);
    moi->reveil = 0;
    if (coupe) return relance ? -ERESTART : -EINTR;
    return udelai && tics >= fin ? -ETIMEDOUT : 0;
}
long fil_appel(long n, u64 a, u64 b, u64 d)
{
    switch (n) {
    case SYS_fil_cree: {
        struct fil_args args;
        if (copyin(&args, a, sizeof args) || !user_ok(b, 4, 1)) return -EFAULT;
        if ((u64)args.entree >= USER_TOP || (u64)args.tls >= USER_TOP) return -EINVAL;
        struct fil *f = fil_alloue(cur);
        if (!f) return -EAGAIN;
        f->tid = pid_nouveau();
        *f->tf = *moi->tf;
        fpu_garde(f->fpu);
        f->tf->rip = (u64)args.entree; f->tf->rdi = (u64)args.arg; f->tf->rsp = (u64)args.pile; f->tf->rbp = 0;
        f->bloques = moi->bloques; f->politique = moi->politique; f->prio = moi->prio; f->fsbase = (u64)args.tls;
        *(i32 *)b = f->tid;
        f->etat = F_PRET;
        return f->tid;
    }
    case SYS_fil_fin: {                 /* a : mot a mettre a zero et a signaler (pthread_join) */
        int reste = 0;
        for (int i = 0; i < NFIL; i++) reste += fils[i].etat != F_LIBRE && fils[i].p == cur && &fils[i] != moi;
        if (!reste) proc_exit(0);
        robuste_libere(moi);
        if (a && !(a % 4) && user_ok(a, 4, 1)) { *(u32 *)a = 0; reveiller((void *)vm_phys(cur->pml4, a, 0)); }
        moi->etat = F_LIBRE;
        sched();
        panique("un fil termine s'est reveille");
    }
    case SYS_futex: return futex(a, b, d, moi->tf->r10);
    case SYS_fil_tls:
        if (a >= USER_TOP) return -EINVAL;
        moi->fsbase = a; msr_fs(a);
        return 0;
    case SYS_gettid: return moi->tid;
    case SYS_set_robust_list:
        if (a >= USER_TOP) return -EINVAL;
        moi->robuste = a;
        return 0;
    case SYS_tkill: {
        struct fil *f = cherche(a);
        if (!f) return -ESRCH;
        if (b >= NSIG) return -EINVAL;
        return b ? signal_fil(f, (int)b) : 0;
    }
    case SYS_fil_sched: {               /* a : tid, b : politique (-1 : lire), d : priorite */
        struct fil *f = cherche(a);
        if (!f) return -ESRCH;
        if ((int)b < 0) return f->politique | (long)f->prio << 8;
        int pol = (int)b, prio = (int)d;
        if (pol > SCHED_RR || (pol == SCHED_OTHER ? prio != 0 : prio < 1 || prio > 99)) return -EINVAL;
        if (cur->euid && pol != SCHED_OTHER) return -EPERM;
        f->politique = pol; f->prio = prio;
        yield();
        return 0;
    }
    case SYS_fil_temps: {
        struct fil *f = cherche(a);
        if (!f) return -ESRCH;
        struct timespec t = { f->temps / HZ, (f->temps % HZ) * (1000000000 / HZ) };
        return copyout(b, &t, sizeof t);
    }
    }
    return -ENOSYS;
}
