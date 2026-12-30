void trap(struct cadre *c)
{
    int user = (c->cs & 3) == 3;
    if (c->vec == 14 && !(c->err & 1) && cur && cur->pml4) {      /* page partie dans l'echange */
        u64 cr2; __asm__ volatile("mov %%cr2,%0" : "=r"(cr2));
        if (vm_echange_faute(cur->pml4, cr2)) return;
    }
    if (c->vec == 128) syscall(c);
    else if (c->vec >= 32) {
        if (c->vec >= 40) outb(0xA0, 0x20);
        outb(0x20, 0x20);
        if (c->vec == 32) {
            tics++;
            compute_mach_factor();
            if (user) tics_utilisateur++;
            if (user) pc_releve(c->rip);
            if (user && cur->prof) prof_tic(c->rip);
            else if (moi && moi->etat == F_PRET) tics_noyau++;
            else tics_repos++;
            if (cur) {
                if (user) cur->utime++; else cur->stime++;
                moi->temps++;
                u64 conso = cur->utime + cur->stime;       /* ulimit -t : SIGXCPU chaque seconde, puis SIGKILL */
                if (cur->lim[1].cur != ~0UL && conso % HZ == 0 && conso / HZ >= cur->lim[1].cur)
                    signal_envoie(cur, conso / HZ >= cur->lim[1].max ? SIGKILL : SIGXCPU);
                for (int k = 0; k < 2; k++)        /* VIRTUAL : mode programme seul ; PROF : les deux */
                    if (cur->it_reste[k] && (k || user) && !--cur->it_reste[k]) {
                        cur->it_reste[k] = cur->it_periode[k];
                        signal_envoie(cur, k ? SIGPROF : SIGVTALRM);
                    }
            }
            for (int i = 0; i < NPROC; i++) {
                struct proc *p = &procs[i];
                if (p->etat == LIBRE) continue;
                if (p->alarme && tics >= p->alarme) {
                    p->alarme = p->alarme_periode ? p->alarme + p->alarme_periode : 0;
                    signal_envoie(p, SIGALRM);
                }
                temps_tic(p);
            }
            for (int i = 0; i < NFIL; i++) {
                struct fil *f = &fils[i];
                if (f->etat == F_DORT && f->reveil && tics >= f->reveil) f->etat = F_PRET, f->canal = NULL;
            }
            serie_irq();
            usb_minuteur();
            net_minuteur();
            if (tics % (HZ / 25 ? HZ / 25 : 1) == 0) ecran_rafraichit();
            if (tics % (HZ / 10) == 0) tty_minuteur();
        } else if (c->vec == 33) clavier_irq();
        else if (c->vec == 36) serie_irq();
        if (user) {
            moi->tf = c;
            if (c->vec == 32) preempte();
            signaux_livre(c, -1);
        }
    } else if (user) {
        /* faute du programme : transformee en signal */
        int s = c->vec == 0 || c->vec == 16 || c->vec == 19 ? SIGFPE : c->vec == 6 ? SIGILL : c->vec == 3 || c->vec == 1 ? SIGTRAP : SIGSEGV;
        moi->tf = c;
        if (c->vec == 14) {             /* page absente d'un fichier projete : la charger, ou SIGBUS */
            u64 cr2; __asm__ volatile("mov %%cr2,%0" : "=r"(cr2));
            vm_compteurs.defauts++;
            int r = faute_page(cr2, (c->err & 2) != 0);
            if (r == 1) return;
            if (r < 0) s = SIGBUS;
        }
        if (cur->act[s].sa_handler == SIG_IGN || (moi->bloques & BIT(s))) proc_exit(s);
        moi->pending |= BIT(s);
        signaux_livre(c, -1);
    } else {
        u64 cr2; __asm__ volatile("mov %%cr2,%0" : "=r"(cr2));
        kprintf("\nexception %u rip=%x cr2=%x err=%x\n", c->vec, c->rip, cr2, c->err);
        panique("faute en mode noyau");
    }
}
