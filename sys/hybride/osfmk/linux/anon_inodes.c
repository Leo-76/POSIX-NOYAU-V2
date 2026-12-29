/* les descripteurs sans fichier (eventfd, timerfd, signalfd, inotify, epoll) : ce qu'ils ont en commun */
#include "linux.h"

struct gnufd gnufds[NGNUFD];

static int g_pret(struct fichier *f)
{
    struct gnufd *g = f->v->prive;
    switch (g->genre) {
    case GL_EVENTFD: return (g->u.ev.compte ? 1 : 0) | (g->u.ev.compte < ~0ull - 1 ? 4 : 0);
    case GL_TIMERFD: return echeances(g) ? 1 : 0;
    case GL_SIGNALFD: return signal_pret(g) ? 1 : 0;
    case GL_INOTIFY: return g->u.in.nombre ? 1 : 0;
    }
    return 0;       /* un epoll ne s'attend pas lui-meme */
}

/* -2 : rien pour l'instant (le noyau endort puis reessaie) ; les erreurs sont rendues par -1 */
static long g_lit(struct vnode *v, long pos, void *p, size_t n)
{
    (void)pos;
    struct gnufd *g = v->prive;
    if (g->genre == GL_EVENTFD || g->genre == GL_TIMERFD) {
        if (n < 8) return -1;
        uint64_t x = g->genre == GL_TIMERFD ? echeances(g) : g->u.ev.compte && g->u.ev.semaphore ? 1 : g->u.ev.compte;
        if (!x) return -2;
        memcpy(p, &x, 8);
        if (g->genre == GL_EVENTFD) g->u.ev.compte -= x;
        else if (g->u.tm.periode) g->u.tm.fin += x * g->u.tm.periode;
        else g->u.tm.fin = 0;
        reveiller(g);                                /* un ecrivain peut attendre de la place */
        return 8;
    }
    if (g->genre == GL_SIGNALFD) {
        size_t fait = 0;
        int s;
        if (n < sizeof(struct signal_lu)) return -1;
        while (fait + sizeof(struct signal_lu) <= n && (s = signal_pret(g))) {
            table.p[pid_courant].attente &= ~SIG(s);
            struct signal_lu o = { s };
            memcpy((char *)p + fait, &o, sizeof o);
            fait += sizeof o;
        }
        return fait ? (long)fait : -2;
    }
    if (g->genre == GL_INOTIFY) {
        size_t fait = 0;
        if (n < sizeof(struct inotify_evt)) return -1;
        while (g->u.in.nombre && fait + sizeof(struct inotify_evt) <= n) {
            memcpy((char *)p + fait, &g->u.in.evt[g->u.in.tete], sizeof(struct inotify_evt));
            fait += sizeof(struct inotify_evt);
            g->u.in.tete = (g->u.in.tete + 1) % NEVT; g->u.in.nombre--;
        }
        return fait ? (long)fait : -2;
    }
    return -1;
}

/* seul un eventfd s'ecrit : 8 octets ajoutes au compte */
static long g_ecrit(struct vnode *v, long pos, const void *p, size_t n)
{
    (void)pos;
    struct gnufd *g = v->prive;
    uint64_t x;
    if (g->genre != GL_EVENTFD || n < 8) return -1;
    memcpy(&x, p, 8);
    if (x == ~0ull) return -1;
    if (x > ~0ull - 1 - g->u.ev.compte) return -2;
    g->u.ev.compte += x;
    reveiller(g);
    return 8;
}

static void g_ferme(struct fichier *f) { ((struct gnufd *)f->v->prive)->genre = GL_LIBRE; }
static const struct vops gl_ops = { g_lit, g_ecrit, 0, 0, 0, 0, g_ferme, 0, g_pret };

long gl_nouveau(int genre, int drapeaux, struct gnufd **g)
{
    if (drapeaux & ~GL_NONBLOCK) return -EINVAL;
    for (int i = 0; i < NGNUFD; i++) if (!gnufds[i].genre) {
        struct gnufd *x = &gnufds[i];
        memset(x, 0, sizeof *x);
        x->v.ops = &gl_ops; x->v.prive = x;
        int fd = fd_ouvre(&courant->fd, &x->v, F_LECTURE | F_ECRITURE | (drapeaux & GL_NONBLOCK ? F_NONBLOQ : 0));
        if (fd < 0) return -ENFILE;
        x->genre = genre;
        *g = x;
        return fd;
    }
    return -ENFILE;
}

struct gnufd *gl_de(int fd, int genre)
{
    struct fichier *f = fd_de(&courant->fd, fd);
    if (!f || f->v->ops != &gl_ops) return NULL;
    struct gnufd *g = f->v->prive;
    return g->genre == genre ? g : NULL;
}

/* a chaque tic : les echeances et les signaux n'ont personne pour reveiller leurs lecteurs */
void linux_horloge(void)
{
    for (int i = 0; i < NGNUFD; i++)
        if (gnufds[i].genre == GL_TIMERFD ? echeances(&gnufds[i]) != 0 : gnufds[i].genre == GL_SIGNALFD)
            reveiller(&gnufds[i]);
}

