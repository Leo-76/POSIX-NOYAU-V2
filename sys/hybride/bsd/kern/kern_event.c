/* kqueue et kevent a la maniere du bsd/kern/kern_event.c de XNU : filtres EVFILT_READ et EVFILT_WRITE,
   niveau seulement. Sont attendables les memes descripteurs que pour epoll. */
#include "xnu.h"

#define NKQ 8
#define NKN 16
static struct kq { int pris; struct vnode v; struct { struct fichier *f; struct kevent e; } n[NKN]; } kqs[NKQ];

static void kq_ferme(struct fichier *f) { ((struct kq *)f->v->prive)->pris = 0; }
static const struct vops kq_ops = { 0, 0, 0, 0, 0, 0, kq_ferme, 0, 0 };

/* un fichier ferme pour de bon sort de toutes les files */
void kqueue_oublie(struct fichier *f)
{
    for (int i = 0; i < NKQ; i++) for (int k = 0; k < NKN; k++) if (kqs[i].n[k].f == f) kqs[i].n[k].f = NULL;
}

long sys_kqueue(void)
{
    for (int i = 0; i < NKQ; i++) if (!kqs[i].pris) {
        struct kq *q = &kqs[i];
        memset(q, 0, sizeof *q);
        q->v.ops = &kq_ops; q->v.prive = q;
        int fd = fd_ouvre(&courant->fd, &q->v, F_LECTURE);
        if (fd < 0) return -ENFILE;
        q->pris = 1;
        return fd;
    }
    return -ENFILE;
}

static long change(struct kq *q, const struct kevent *c)
{
    struct fichier *f = fd_de(&courant->fd, (int)c->ident);
    if (!f) return -EBADF;
    if ((c->filter != EVFILT_READ && c->filter != EVFILT_WRITE) || !f->v->ops->pret) return -EINVAL;
    int ici = -1, libre = -1;
    for (int k = 0; k < NKN; k++) {
        if (q->n[k].f == f && q->n[k].e.filter == c->filter) ici = k;
        else if (!q->n[k].f && libre < 0) libre = k;
    }
    if (c->flags & EV_DELETE) {
        if (ici < 0) return -ENOENT;
        q->n[ici].f = NULL;
        return 0;
    }
    if (!(c->flags & EV_ADD)) return -EINVAL;
    if (ici < 0) ici = libre;
    if (ici < 0) return -ENOSPC;
    q->n[ici].f = f; q->n[ici].e = *c;
    return 0;
}

/* comme kevent(2) : applique les changements, puis attend au plus ms (negatif : sans limite) */
long sys_kevent(int kqfd, uint64_t uch, int nch, uint64_t uev, int nev, long ms)
{
    struct fichier *fq = fd_de(&courant->fd, kqfd);
    if (!fq || fq->v->ops != &kq_ops) return -EBADF;
    struct kq *q = fq->v->prive;
    if (nch < 0 || nev < 0 || nch > NKN) return -EINVAL;
    for (int i = 0; i < nch; i++) {
        struct kevent c;
        if (copie_de(&c, uch + (uint64_t)i * sizeof c, sizeof c)) return -EFAULT;
        long r = change(q, &c);
        if (r) return r;
    }
    if (!nev) return 0;
    uint64_t fin = ms > 0 ? tics + ((uint64_t)ms * HZ + 999) / 1000 : tics;
    for (;;) {
        int n = 0;
        for (int k = 0; k < NKN && n < nev; k++) {
            struct fichier *f = q->n[k].f;
            if (!f) continue;
            int etat = f->v->ops->pret(f);
            if (!(etat & (q->n[k].e.filter == EVFILT_READ ? 1 | 16 : 4 | 16))) continue;
            struct kevent e = q->n[k].e;
            e.flags = etat & 16 ? EV_EOF : 0;
            if (copie_vers(uev + (uint64_t)n * sizeof e, &e, sizeof e)) return -EFAULT;
            n++;
        }
        if (n || (ms >= 0 && tics >= fin)) return n;
        patiente();
    }
}
