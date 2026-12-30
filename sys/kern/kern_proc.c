/* l'appel kinfo : decrire un processus, ses fils d'execution, sa memoire, ses
   descripteurs et ses signaux, comme le sysctl kern.proc de BSD */
#include "k.h"
#include "sys/user.h"

/* la sortie : au plus max entrees rangees, toutes comptees */
struct sortie { u64 adresse; long max, n; int faute; };

static void range(struct sortie *s, const void *e, u64 taille)
{
    if (s->n < s->max && copyout(s->adresse + (u64)s->n * taille, e, taille)) s->faute = 1;
    s->n++;
}

static u64 taille_memoire(const struct proc *p)
{
    u64 t = p->brk - USER_BASE + USER_PILE_PAGES * PAGE;
    for (int i = 0; i < NREGION; i++) if (p->regions[i].fin) t += p->regions[i].fin - p->regions[i].debut;
    return t;
}

static void processus(struct proc *p, struct sortie *s)
{
    struct kinfo_proc k;
    memset(&k, 0, sizeof k);
    k.ki_pid = p->pid; k.ki_ppid = p->ppid; k.ki_pgid = p->pgid; k.ki_sid = p->sid;
    k.ki_uid = p->euid; k.ki_ruid = p->uid; k.ki_svuid = p->suid;
    k.ki_gid = p->egid; k.ki_rgid = p->gid; k.ki_svgid = p->sgid;
    k.ki_ngroups = p->ngroupes;
    memcpy(k.ki_groups, p->groupes, sizeof k.ki_groups);
    int pret = 0;
    for (int i = 0; i < NFIL; i++) if (fils[i].etat != F_LIBRE && fils[i].p == p) k.ki_nthreads++, pret |= fils[i].etat == F_PRET;
    for (int i = 0; i < OPEN_MAX; i++) k.ki_nfds += p->fd[i] != NULL;
    k.ki_nice = p->nice;
    k.ki_stat = p->etat == ZOMBIE ? 'Z' : p->etat == ARRETE ? 'T' : pret ? 'R' : 'S';
    k.ki_flags = (p->sugid ? P_SUGID : 0) | (p->faucheur ? P_REAPER : 0) | (p->sans_trace ? P_NOTRACE : 0)
               | (p->sans_privilege ? P_NONEWPRIVS : 0) | (p->ktr ? P_KTRACE : 0) | (p->suivi ? P_TRACED : 0);
    k.ki_pdeathsig = p->sig_pere;
    k.ki_size = p->etat == ZOMBIE ? 0 : taille_memoire(p);
    k.ki_runtime = p->utime + p->stime;
    memcpy(k.ki_comm, p->nom, sizeof k.ki_comm);
    range(s, &k, sizeof k);
}

static void fils_execution(struct proc *p, struct sortie *s)
{
    for (int i = 0; i < NFIL; i++) {
        struct fil *f = &fils[i];
        if (f->etat == F_LIBRE || f->p != p) continue;
        struct kinfo_thread k;
        memset(&k, 0, sizeof k);
        k.kt_tid = f->tid;
        k.kt_stat = f->etat == F_PRET ? 'R' : 'S';
        k.kt_policy = f->politique; k.kt_prio = f->prio;
        k.kt_runtime = f->temps;
        range(s, &k, sizeof k);
    }
}

static void zone(struct sortie *s, u64 debut, u64 fin, int prot, int genre, int partage, u64 decalage, u64 ino)
{
    if (fin <= debut) return;
    struct kinfo_vmentry v;
    memset(&v, 0, sizeof v);
    v.kve_start = debut; v.kve_end = fin; v.kve_offset = decalage; v.kve_ino = ino;
    v.kve_protection = prot; v.kve_type = genre; v.kve_shared = partage;
    range(s, &v, sizeof v);
}

/* le programme charge par execve (code et donnees ensemble), le tas, les projections, la pile */
static void memoire(struct proc *p, struct sortie *s)
{
    zone(s, USER_BASE, p->brk_debut, PROT_READ | PROT_WRITE | PROT_EXEC, KVME_TYPE_PROGRAMME, 0, 0, 0);
    zone(s, p->brk_debut, p->brk, PROT_READ | PROT_WRITE, KVME_TYPE_TAS, 0, 0, 0);
    for (int i = 0; i < NREGION; i++) {
        struct region *r = &p->regions[i];
        if (r->fin)
            zone(s, r->debut, r->fin, r->prot, r->shm ? KVME_TYPE_PARTAGE : r->ip ? KVME_TYPE_FICHIER : KVME_TYPE_ANONYME,
                 r->partage, r->off, r->ip ? r->ip->ino : 0);
    }
    zone(s, USER_PILE_HAUT - USER_PILE_PAGES * PAGE, USER_PILE_HAUT, PROT_READ | PROT_WRITE, KVME_TYPE_PILE, 0, 0, 0);
}

static void descripteurs(struct proc *p, struct sortie *s)
{
    for (int i = 0; i < OPEN_MAX; i++) {
        struct file *f = p->fd[i];
        if (!f) continue;
        struct kinfo_file k;
        memset(&k, 0, sizeof k);
        k.kf_fd = i;
        k.kf_type = f->kq ? KF_TYPE_KQUEUE : f->sock ? KF_TYPE_SOCKET : f->pipe ? KF_TYPE_PIPE
                  : !f->ip ? KF_TYPE_VNODE : S_ISDIR(f->ip->mode) ? KF_TYPE_DIR : S_ISCHR(f->ip->mode) ? KF_TYPE_CHR : KF_TYPE_VNODE;
        k.kf_flags = f->flags;
        k.kf_cloexec = p->cloexec >> i & 1;
        k.kf_ref = f->refs;
        if (f->ip) k.kf_ino = f->ip->ino, k.kf_size = f->ip->size;
        k.kf_offset = f->off;
        range(s, &k, sizeof k);
    }
}

static void signaux(struct proc *p, struct sortie *s)
{
    for (int i = 1; i < NSIG; i++) {
        struct kinfo_sigact k;
        memset(&k, 0, sizeof k);
        k.ks_signo = i;
        k.ks_handler = (u64)p->act[i].sa_handler;
        k.ks_flags = (int)p->act[i].sa_flags;
        k.ks_pending = (p->pending & BIT(i)) != 0;
        range(s, &k, sizeof k);
    }
}

/* a : demande + 256 * pid (0 : le processus courant) ; rend le nombre d'entrees */
long sys_kinfo(u64 a, u64 adresse, u64 max)
{
    int quoi = (int)(a & 255), pid = (int)(a >> 8);
    struct proc *p = pid ? NULL : cur;
    for (int i = 0; i < NPROC && !p; i++) if (procs[i].etat != LIBRE && procs[i].pid == pid) p = &procs[i];
    if (!p) return -ESRCH;
    if (quoi < KINFO_PROC || quoi > KINFO_SIGS || (long)max < 0) return -EINVAL;
    /* la description generale est publique, comme pour ps */
    if (quoi != KINFO_PROC && cur->euid && (cur->euid != p->uid || p->sugid)) return -EPERM;
    if (quoi != KINFO_PROC && p->etat == ZOMBIE) return -ESRCH;
    struct sortie s = { adresse, (long)max, 0, 0 };
    switch (quoi) {
    case KINFO_PROC: processus(p, &s); break;
    case KINFO_THREADS: fils_execution(p, &s); break;
    case KINFO_VMMAP: memoire(p, &s); break;
    case KINFO_FILES: descripteurs(p, &s); break;
    case KINFO_SIGS: signaux(p, &s); break;
    }
    return s.faute ? -EFAULT : s.n;
}
