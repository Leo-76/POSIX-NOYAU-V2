/* kqueue et kevent : une file par descripteur, ou un processus range les
   conditions qu'il surveille (lecture, ecriture, minuteur, signal volontaire).
   Les conditions sont reexaminees a chaque tic, comme pour poll. */
#include "k.h"
#include "sys/event.h"

#define NKQ 16                  /* files ouvertes dans le systeme */
#define NNOTE 32                /* conditions par file */

struct note {
    u8 prise, active, vue;      /* vue : etat deja signale (EV_CLEAR) */
    short filtre;
    u16 drapeaux;
    u32 fdrapeaux;
    u64 ident, udata;
    i64 donnee;                 /* minuteur : periode en tics */
    u64 echeance;               /* minuteur : tic de la prochaine */
};
struct kqueue {
    int refs, pid;              /* descripteurs ouverts ; processus createur */
    struct note n[NNOTE];
};
static struct kqueue files_kq[NKQ];

long sys_kqueue(int drapeaux)
{
    if (drapeaux & ~O_CLOEXEC) return -EINVAL;
    struct kqueue *q = NULL;
    for (int i = 0; i < NKQ && !q; i++) if (!files_kq[i].refs) q = &files_kq[i];
    if (!q) return -ENFILE;
    int fd = fd_libre(0);
    if (fd < 0) return fd;
    struct file *f = file_alloue();
    if (!f) return -ENFILE;
    /* un inode sans nom ni type : les appels sur les fichiers le refusent */
    struct inode *ip = ialloc(0600, 0);
    if (!ip) { f->refs = 0; return -ENFILE; }
    memset(q, 0, sizeof *q);
    q->refs = 1;
    q->pid = cur->pid;
    f->ip = iget(ip);
    f->kq = q;
    f->flags = O_RDWR;
    cur->fd[fd] = f;
    if (drapeaux & O_CLOEXEC) cur->cloexec |= 1u << fd;
    else cur->cloexec &= ~(1u << fd);
    return fd;
}

void kqueue_ferme(struct kqueue *q) { q->refs = 0; }

/* un descripteur du processus courant se ferme : ses conditions disparaissent */
void knote_fdclose(int fd)
{
    for (int i = 0; i < NKQ; i++) {
        struct kqueue *q = &files_kq[i];
        if (!q->refs || q->pid != cur->pid) continue;
        for (int k = 0; k < NNOTE; k++) {
            struct note *n = &q->n[k];
            if (n->prise && (n->filtre == EVFILT_READ || n->filtre == EVFILT_WRITE) && n->ident == (u64)fd) n->prise = 0;
        }
    }
}

/* la condition est-elle vraie ? remplit donnee et les drapeaux EV_EOF */
static int vraie(struct note *n, i64 *donnee, u16 *fin)
{
    *donnee = 0;
    *fin = 0;
    if (n->filtre == EVFILT_TIMER) {
        if (tics < n->echeance) return 0;
        *donnee = (i64)((tics - n->echeance) / (u64)n->donnee) + 1;
        return 1;
    }
    if (n->filtre == EVFILT_USER) return n->active;
    struct file *f = fd_get((int)n->ident);
    if (!f || f->kq) return 0;
    int ecriture = n->filtre == EVFILT_WRITE;
    if (f->gl) return (gl_etat(f) & (ecriture ? POLLOUT : POLLIN)) != 0;
    struct pipe *p = f->pipe;
    if (p) {
        u32 dedans = p->ecrit - p->lu;
        if (ecriture) {
            if (!p->lecteurs) { *fin = EV_EOF; return 1; }
            *donnee = PIPE_BUF - dedans;
            return dedans < PIPE_BUF;
        }
        *donnee = dedans;
        if (!p->ecrivains) *fin = EV_EOF;
        return dedans || !p->ecrivains;
    }
    if (f->sock) {
        int s = sock_poll(f->sock);
        if (s & 4) *fin = EV_EOF;
        return s >> (ecriture ? 1 : 0) & 1 || *fin;
    }
    if (S_ISCHR(f->ip->mode)) return tty_pret(f->ip->rdev, ecriture);
    /* fichier ordinaire : octets restants a lire ; on peut toujours ecrire */
    if (ecriture) return 1;
    *donnee = (i64)f->ip->size - (i64)f->off;
    return *donnee != 0;
}

/* applique un changement ; rend 0 ou une erreur */
static long applique(struct kqueue *q, const struct kevent *c)
{
    if (c->filter != EVFILT_READ && c->filter != EVFILT_WRITE && c->filter != EVFILT_TIMER && c->filter != EVFILT_USER)
        return -EINVAL;
    if (c->filter == EVFILT_READ || c->filter == EVFILT_WRITE) {
        struct file *f = c->ident < OPEN_MAX ? fd_get((int)c->ident) : NULL;
        if (!f || f->kq) return -EBADF;
    }
    struct note *n = NULL, *libre = NULL;
    for (int k = 0; k < NNOTE; k++) {
        if (!q->n[k].prise) { if (!libre) libre = &q->n[k]; }
        else if (q->n[k].ident == c->ident && q->n[k].filtre == c->filter) n = &q->n[k];
    }
    if (c->flags & EV_DELETE) {
        if (!n) return -ENOENT;
        n->prise = 0;
        return 0;
    }
    if (c->filter == EVFILT_TIMER && (c->flags & EV_ADD)) {
        /* periode en millisecondes, ou dans l'unite de fflags */
        i64 ms = c->data;
        if (ms < 0 || ms > 1000000000L) return -EINVAL;
        if (c->fflags == NOTE_SECONDS) ms *= 1000;
        else if (c->fflags) return -EINVAL;
    }
    if (c->flags & EV_ADD) {
        if (!n) {
            if (!libre) return -ENOMEM;
            n = libre;
            memset(n, 0, sizeof *n);
            n->prise = 1;
            n->ident = c->ident;
            n->filtre = c->filter;
        }
        n->drapeaux = c->flags & (EV_ONESHOT | EV_CLEAR | EV_DISABLE);
        n->udata = (u64)c->udata;
        n->vue = 0;
        if (n->filtre == EVFILT_TIMER) {
            i64 ms = c->fflags == NOTE_SECONDS ? c->data * 1000 : c->data;
            n->donnee = (ms * HZ + 999) / 1000;
            if (!n->donnee) n->donnee = 1;
            n->echeance = tics + n->donnee;
        }
    }
    if (!n) return -ENOENT;
    if (c->flags & EV_ENABLE) n->drapeaux &= ~EV_DISABLE;
    if (c->flags & EV_DISABLE) n->drapeaux |= EV_DISABLE;
    if (n->filtre == EVFILT_USER) {
        n->fdrapeaux = (n->fdrapeaux | c->fflags) & NOTE_FFLAGSMASK;
        if (c->fflags & NOTE_TRIGGER) n->active = 1;
    }
    return 0;
}

/* range au plus max evenements prets ; consomme ceux qui le demandent */
static long ramasse(struct kqueue *q, u64 sortie, int max)
{
    int rendus = 0;
    for (int k = 0; k < NNOTE && rendus < max; k++) {
        struct note *n = &q->n[k];
        if (!n->prise || (n->drapeaux & EV_DISABLE)) continue;
        i64 donnee;
        u16 fin;
        if (!vraie(n, &donnee, &fin)) { n->vue = 0; continue; }
        /* EV_CLEAR sur un descripteur : une fois par passage a l'etat pret */
        if ((n->drapeaux & EV_CLEAR) && n->vue && (n->filtre == EVFILT_READ || n->filtre == EVFILT_WRITE)) continue;
        struct kevent e;
        memset(&e, 0, sizeof e);
        e.ident = n->ident;
        e.filter = n->filtre;
        e.flags = n->drapeaux | fin;
        e.fflags = n->fdrapeaux;
        e.data = donnee;
        e.udata = (void *)n->udata;
        if (copyout(sortie + rendus * sizeof e, &e, sizeof e)) return -EFAULT;
        rendus++;
        n->vue = 1;
        if (n->filtre == EVFILT_TIMER) n->echeance += (u64)donnee * (u64)n->donnee;
        if (n->filtre == EVFILT_USER && (n->drapeaux & EV_CLEAR)) n->active = 0, n->fdrapeaux = 0;
        if (n->drapeaux & EV_ONESHOT) n->prise = 0;
    }
    return rendus;
}

long sys_kevent(int fd, u64 uarg)
{
    struct kevent_appel a;
    if (copyin(&a, uarg, sizeof a)) return -EFAULT;
    struct file *f = fd_get(fd);
    if (!f || !f->kq) return -EBADF;
    struct kqueue *q = f->kq;
    /* les descripteurs surveilles sont ceux du createur : la file ne s'herite pas */
    if (q->pid != cur->pid) return -EBADF;
    if (a.nchanges < 0 || a.nevents < 0) return -EINVAL;
    int erreurs = 0;
    for (int i = 0; i < a.nchanges; i++) {
        struct kevent c;
        if (copyin(&c, (u64)a.changelist + i * sizeof c, sizeof c)) return -EFAULT;
        long r = applique(q, &c);
        if (!r) continue;
        if (erreurs >= a.nevents) return r;
        c.flags = EV_ERROR;
        c.data = -r;
        if (copyout((u64)a.eventlist + erreurs * sizeof c, &c, sizeof c)) return -EFAULT;
        erreurs++;
    }
    if (erreurs || !a.nevents) return erreurs;
    u64 fin = 0;
    if (a.timeout) {
        struct timespec t;
        if (copyin(&t, (u64)a.timeout, sizeof t)) return -EFAULT;
        if (t.tv_sec < 0 || t.tv_nsec < 0 || t.tv_nsec >= 1000000000) return -EINVAL;
        fin = tics + t.tv_sec * HZ + (t.tv_nsec + 1000000000 / HZ - 1) / (1000000000 / HZ);
    }
    f->refs++;
    moi->tenu = f;
    long r;
    for (;;) {
        r = ramasse(q, (u64)a.eventlist, a.nevents);
        if (r || (a.timeout && tics >= fin)) break;
        moi->reveil = tics + 1;
        int coupe = dormir(&moi->reveil);
        moi->reveil = 0;
        if (coupe) { r = -EINTR; break; }
    }
    moi->tenu = NULL;
    file_lache(f);
    return r;
}
