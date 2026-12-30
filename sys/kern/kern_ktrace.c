/* ktrace et utrace, a la maniere de BSD. Chaque enregistrement est ecrit d'un
   seul coup a la fin du fichier : le noyau n'est pas preemptible. */
#include "k.h"
#include "sys/ktrace.h"

#define DONNEES 256

void ktrace_arrete(struct proc *p)
{
    if (p->ktr) iput(p->ktr);
    p->ktr = NULL;
    p->ktr_points = 0;
    p->ktr_root = 0;
}

void ktrace_herite(struct proc *fils_)
{
    if (!cur->ktr || !(cur->ktr_points & KTRFAC_INHERIT)) return;
    fils_->ktr = iget(cur->ktr);
    fils_->ktr_points = cur->ktr_points;
    fils_->ktr_root = cur->ktr_root;
}

static void ecrit(int genre, const void *donnees, u64 n)
{
    static struct { struct ktr_header h; u8 d[DONNEES]; } e;    /* noyau non preemptible */
    if (!cur->ktr || !(cur->ktr_points & (1u << genre))) return;
    if (n > DONNEES) n = DONNEES;
    memset(&e.h, 0, sizeof e.h);
    e.h.ktr_len = (int)n;
    e.h.ktr_type = (short)genre;
    e.h.ktr_pid = cur->pid;
    e.h.ktr_tid = moi->tid;
    u64 t = heure_frac + tics;
    e.h.ktr_sec = heure_boot + (long)(t / HZ);
    e.h.ktr_usec = (long)(t % HZ) * (1000000 / HZ);
    memcpy(e.h.ktr_comm, cur->nom, sizeof e.h.ktr_comm);
    memcpy(e.d, donnees, n);
    long total = (long)(sizeof e.h + n);
    /* fichier plein : la trace s'arrete plutot que de continuer avec des trous */
    if (inode_ecrit(cur->ktr, &e, cur->ktr->size, total) != total) ktrace_arrete(cur);
}

void ktrace_appel(const struct trace_appel *t, u64 quatrieme)
{
    struct ktr_syscall s = { (long)t->num, { t->a, t->b, t->c, quatrieme } };
    ecrit(KTR_SYSCALL, &s, sizeof s);
    if (t->chemin[0]) ecrit(KTR_NAMEI, t->chemin, strlen(t->chemin));
}

void ktrace_retour(u64 num, long r)
{
    struct ktr_sysret s = { (long)num, 0, r };
    if (r == -ERESTART || r == -ERESTART_NOHAND) s.ktr_error = EINTR, s.ktr_retval = -1;
    else if (r < 0 && r > -4096) s.ktr_error = -r, s.ktr_retval = -1;
    ecrit(KTR_SYSRET, &s, sizeof s);
}

void ktrace_signal(int sig, int code, u64 action)
{
    struct ktr_psig s = { sig, code, action };
    ecrit(KTR_PSIG, &s, sizeof s);
}

long sys_utrace(u64 adresse, u64 n)
{
    u8 d[KTR_USER_MAXLEN];
    if (n > sizeof d) return -EINVAL;
    if (copyin(d, adresse, n)) return -EFAULT;
    ecrit(KTR_USER, d, n);
    return 0;
}

/* root, ou le meme utilisateur sur un processus qui n'a pas change d'identite
   et dont la trace n'a pas ete posee par root */
static int permis(struct proc *p)
{
    if (!cur->euid) return 1;
    return !p->ktr_root && !p->sugid && cur->euid == p->uid && cur->euid == p->euid && cur->euid == p->suid
        && cur->egid == p->gid && cur->egid == p->egid && cur->egid == p->sgid;
}

static int descend_de(struct proc *p, int pid)
{
    for (int i = 0; i < NPROC && p; i++) {
        if (p->ppid == pid) return 1;
        struct proc *pere = NULL;
        for (int k = 0; k < NPROC; k++) if (procs[k].etat != LIBRE && procs[k].pid == p->ppid) pere = &procs[k];
        p = pere;
    }
    return 0;
}

static int vise(struct proc *p, int pid, int descendants)
{
    if (pid > 0) return p->pid == pid || (descendants && descend_de(p, pid));
    if (p->pgid == -pid) return 1;
    if (descendants)
        for (int i = 0; i < NPROC; i++)
            if (procs[i].etat != LIBRE && procs[i].pgid == -pid && descend_de(p, procs[i].pid)) return 1;
    return 0;
}

long sys_ktrace(u64 chemin, u64 ops_points, int pid)
{
    int ops = (int)(ops_points & 0xff), descendants = ops & KTRFLAG_DESCEND, op = ops & 3;
    u32 points = (u32)(ops_points >> 8);
    if ((ops & ~7) || op > KTROP_CLEARFILE || (points & ~(KTRFAC_TOUS | KTRFAC_INHERIT))) return -EINVAL;
    struct inode *ip = NULL;
    if (op == KTROP_SET || op == KTROP_CLEARFILE) {
        char c[PATH_MAX];
        long r = copyinstr(c, chemin, sizeof c);
        if (r < 0) return r;
        if ((r = namei(c, &ip))) return r;
        if (!S_ISREG(ip->mode)) return -EINVAL;
        if ((r = permission(ip, W_OK))) return r;
    }
    if (op == KTROP_CLEARFILE) {
        iget(ip);
        for (int i = 0; i < NPROC; i++)
            if (procs[i].etat != LIBRE && procs[i].ktr == ip && permis(&procs[i])) ktrace_arrete(&procs[i]);
        iput(ip);
        return 0;
    }
    int tous = op == KTROP_CLEAR && pid == -1;
    if (!pid || (op == KTROP_SET && (!(points & KTRFAC_TOUS) || pid == -1))) return -EINVAL;
    int vus = 0, faits = 0;
    for (int i = 0; i < NPROC; i++) {
        struct proc *p = &procs[i];
        if (p->etat == LIBRE || p->etat == ZOMBIE || (!tous && !vise(p, pid, descendants))) continue;
        vus++;
        if (!permis(p) || (op == KTROP_SET && p->sans_trace)) continue;
        faits++;
        if (op == KTROP_CLEAR) {
            if (!(p->ktr_points &= ~points) || !(p->ktr_points & KTRFAC_TOUS)) ktrace_arrete(p);
            continue;
        }
        u32 avant = p->ktr_points;
        iget(ip);
        ktrace_arrete(p);
        droits_abaisse(ip);
        p->ktr = ip;
        p->ktr_points = avant | points;
        p->ktr_root = !cur->euid;
    }
    return !vus ? -ESRCH : !faits ? -EPERM : 0;
}
