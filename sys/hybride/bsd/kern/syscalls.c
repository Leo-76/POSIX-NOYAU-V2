/* Appels systeme. Tout pointeur venu d'un programme est verifie avant d'etre suivi. */
#include "proc.h"
#include "compat.h"
#include <abi.h>

static int u_ok(uint64_t p, size_t n, int ecrit) { return !n || !esp_verifie(courant->esp, p, n, ecrit); }
/* copie une chaine utilisateur ; -1 : adresse invalide ou trop longue */
static int u_chaine(uint64_t p, char *d, size_t max)
{
    for (size_t i = 0; i < max; i++, p++) {
        if ((!i || !(p & (PAGE - 1))) && !u_ok(p, 1, 0)) return -1;
        if (!(d[i] = *(const char *)p)) return (int)i;
    }
    return -1;
}

static void reveil(void *canal) { reveiller(canal); }

/* chemin utilisateur -> chemin normalise depuis le repertoire courant */
static int u_path(uint64_t p, char d[96])
{
    char t[96];
    if (u_chaine(p, t, sizeof t) <= 0) return -1;
    return fs_chemin(courant->cwd, t, d, 96);
}
/* -2 : rien pour l'instant ; on dort sur le canal de la ressource puis on reessaie */
static long bloquant(int d, uint64_t p, size_t n, int ecrit)
{
    size_t fait = 0;
    for (;;) {
        struct fichier *f = fd_de(&courant->fd, d);
        if (!f || !u_ok(p, n, !ecrit)) return -1;
        long r = ecrit ? fd_ecrit(&courant->fd, d, (const void *)(p + fait), n - fait)
                       : fd_lit(&courant->fd, d, (void *)p, n);
        if (r == -2 && f->mode & F_NONBLOQ) return fait ? (long)fait : -EAGAIN;
        if (r == -2) { dormir(f->v->prive ? f->v->prive : f->v->ops->attente); continue; }
        if (!ecrit) return r;
        if (r < 0) return fait ? (long)fait : -1;
        if (r > 0) compat_modifie(f->v);
        fait += (size_t)r;
        if (fait >= n || !r) return (long)fait;
    }
}

static long s_exec(struct cadre_trap *c)
{
    char nom[96], args[1024];
    size_t lg = 0;
    int argc = 0;
    if (u_path(c->rdi, nom) < 0) return -1;
    for (uint64_t av = c->rsi; ; av += 8) {
        if (!u_ok(av, 8, 0)) return -1;
        uint64_t p = *(uint64_t *)av;
        if (!p) break;
        int n = argc < 32 ? u_chaine(p, args + lg, sizeof args - lg) : -1;
        if (n < 0) return -1;
        lg += (size_t)n + 1;
        argc++;
    }
    return proc_exec(c, nom, args, argc, lg);
}

static long appel(struct cadre_trap *c)
{
    uint64_t a = c->rdi, b = c->rsi, n = c->rdx;
    switch (c->rax) {
    case SYS_exit: proc_quitte((int)a);
    case SYS_fork: return proc_fork(c);
    case SYS_exec: return s_exec(c);
    case SYS_wait: {
        if (a && !u_ok(a, sizeof(int), 1)) return -1;
        int code = 0, r = proc_attend(&code);
        if (r > 0 && a && u_ok(a, sizeof(int), 1)) *(int *)a = code;
        return r;
    }
    case SYS_getpid: return pid_courant;
    case SYS_read: return bloquant((int)a, b, n, 0);
    case SYS_write: return bloquant((int)a, b, n, 1);
    case SYS_open: {
        char t[96];
        if (u_path(a, t)) return -1;
        struct vnode *avant = fs_vnode(t);
        long taille = avant ? avant->taille : 0;
        int d = fs_ouvre(&courant->fd, t, (int)b);
        if (d >= 0 && !avant) compat_cree(t);
        else if (d >= 0 && avant->taille != taille) compat_modifie(avant);
        return d;
    }
    case SYS_close: return fd_ferme(&courant->fd, (int)a);
    case SYS_dup2: return fd_dup2(&courant->fd, (int)a, (int)b);
    case SYS_pipe: {
        int d[2];
        if (!u_ok(a, sizeof d, 1) || tube_ouvre(&courant->fd, d)) return -1;
        if (!u_ok(a, sizeof d, 1)) return -1;
        memcpy((void *)a, d, sizeof d);
        return 0;
    }
    case SYS_mkdir: {
        char t[96];
        if (u_path(a, t) || fs_mkdir(t)) return -1;
        compat_cree(t);
        return 0;
    }
    case SYS_unlink: {
        char t[96];
        if (u_path(a, t)) return -1;
        struct vnode *v = fs_vnode(t);           /* sert seulement de repere une fois supprime */
        if (fs_supprime(t)) return -1;
        compat_supprime(t, v);
        return 0;
    }
    case SYS_chdir: {
        char t[96]; struct entree_sys e;
        if (u_path(a, t) || fs_stat(t, &e) || !e.rep) return -1;
        strlcpy(courant->cwd, t, sizeof courant->cwd);
        return 0;
    }
    case SYS_stat: {
        char t[96]; struct entree_sys e;
        if (u_path(a, t) || fs_stat(t, &e) || !u_ok(b, sizeof e, 1)) return -1;
        memcpy((void *)b, &e, sizeof e);
        return 0;
    }
    case SYS_entree: {                           /* (descripteur, rang, sortie) */
        struct fichier *f = fd_de(&courant->fd, (int)a);
        if (!f || !f->v->rep) return -1;
        struct vnode *v = f->v;
        while (v->monte) v = v->monte;
        struct entree_sys e; memset(&e, 0, sizeof e);
        if (!v->ops->entree || v->ops->entree(v, (int)b, e.nom, &e.rep, &e.taille) || !u_ok(n, sizeof e, 1)) return -1;
        memcpy((void *)n, &e, sizeof e);
        return 0;
    }
    case SYS_sync: fs_sync(); return 0;
    case SYS_ping: {                             /* (adresse, numero) : duree en tics, ou -1 */
        uint64_t debut = tics;
        if (net_ping((uint32_t)a, (int)b)) return -1;
        while (tics - debut < 2 * HZ) {
            long r = net_ping_reponse();
            if (r != -2) return (long)(tics - debut);
            static struct callout m;
            callout_reset(&roue, &m, 1, reveil, &m);
            dormir(&m);
        }
        return -1;
    }
    case SYS_tcp: {                              /* (adresse, port) : descripteur connecte */
        int d = net_tcp(&courant->fd, (uint32_t)a, (int)b);
        if (d < 0) return -1;
        for (;;) {
            int r = net_tcp_etat(&courant->fd, d);
            if (r == 1) return d;
            if (r == -1) { fd_ferme(&courant->fd, d); return -1; }
            dormir(fd_de(&courant->fd, d)->v->prive);
        }
    }
    case SYS_groupe: return pr_setpgid(&table, a ? (int)a : pid_courant, (int)b);
    case SYS_avant: table.avant_plan = a ? (int)a : table.p[pid_courant].groupe; return 0;
    case SYS_ignore:
        if (!a || a >= NSIG_ || a == SKILL || a == SSTOP) return -1;
        if (b) table.p[pid_courant].ignores |= SIG(a); else table.p[pid_courant].ignores &= ~SIG(a);
        return 0;
    case SYS_proc: {                             /* (numero, sortie) : 1 s'il existe */
        if (a >= PMAX || !u_ok(b, sizeof(struct proc_sys), 1)) return -1;
        struct processus *p = &table.p[a];
        if (p->etat == E_LIBRE) return 0;
        struct proc_sys s = { (int)a, p->parent, p->groupe, p->etat, 0, "" };
        if (procs[a].vivant) {
            struct proc *o = &ordo.p[procs[a].ordo];
            s.tics = o->tics;
            if (o->etat == P_DORT && p->etat == E_VIF) s.etat = 0;       /* endormi */
        }
        strlcpy(s.nom, procs[a].nom, sizeof s.nom);
        memcpy((void *)b, &s, sizeof s);
        return 1;
    }
    case SYS_prise: return prise_cree(&courant->fd, (int)a);
    case SYS_lie: { char t[32]; return u_chaine(b, t, sizeof t) < 0 ? -1 : prise_lie(&courant->fd, (int)a, t); }
    case SYS_connecte: { char t[32]; return u_chaine(b, t, sizeof t) < 0 ? -1 : prise_connecte(&courant->fd, (int)a, t); }
    case SYS_ecoute: return prise_ecoute(&courant->fd, (int)a, (int)b);
    case SYS_accepte:
        for (;;) {
            struct fichier *f = fd_de(&courant->fd, (int)a);
            long r = prise_accepte(&courant->fd, (int)a);
            if (r != -2) return r;
            dormir(f->v->ops->attente);
        }
    case SYS_sbrk: {
        uint64_t ancien = courant->esp->tas, neuf = ancien + a;
        if (neuf < courant->esp->tas0 || neuf > courant->esp->tas0 + (64u << 20)) return -1;
        courant->esp->tas = neuf;
        return (long)ancien;
    }
    case SYS_kill: return proc_tue((int)a, (int)b);
    case SYS_dort: {
        /* une minuterie (import/design/callout) par processus */
        static struct callout m[PMAX];
        callout_reset(&roue, &m[pid_courant], a, reveil, &m[pid_courant]);
        dormir(&m[pid_courant]);
        return 0;
    }
    case SYS_tics: return (long)tics;
    case SYS_eteint: fs_sync(); eteindre(0);
    case SYS_nice:
        if ((int)a < -20 || (int)a > 20) return -1;
        ordo.p[courant->ordo].nice = (int)a;
        return 0;
    case SYS_stats: {
        if (!u_ok(a, sizeof(struct stats_sys), 1)) return -1;
        *(struct stats_sys *)a = (struct stats_sys){ vm_fautes, vm_copies, vm_evictions, vm_retours,
                                                     (unsigned long)pages_libres(), tics, 0, 0 };
        fs_stats(&((struct stats_sys *)a)->disque_lus, &((struct stats_sys *)a)->disque_ecrits);
        return 0;
    }
    }
    return -1;
}

void syscall(struct cadre_trap *c)
{
    long r = c->rax >= SYS_LINUX ? compat_appel(c) : appel(c);
    c->rax = (uint64_t)r;
}
