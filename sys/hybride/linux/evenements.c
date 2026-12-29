/* eventfd, timerfd, signalfd et inotify : des descripteurs qu'on lit, et que epoll sait attendre */
#include "linux.h"

struct gnufd gnufds[NGNUFD];

static uint64_t echeances(struct gnufd *g)
{
    if (!g->u.tm.fin || tics < g->u.tm.fin) return 0;
    return g->u.tm.periode ? (tics - g->u.tm.fin) / g->u.tm.periode + 1 : 1;
}

/* signalfd : un signal bloque en attente du lecteur, ou 0 */
static int signal_pret(struct gnufd *g)
{
    unsigned m = table.p[pid_courant].attente & g->u.masque;
    for (int s = 1; s < NSIG_; s++) if (m & SIG(s)) return s;
    return 0;
}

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

/* ---------- eventfd ---------- */
long sys_eventfd(uint64_t depart, int drapeaux)
{
    struct gnufd *g;
    long fd = gl_nouveau(GL_EVENTFD, drapeaux & ~EFD_SEMAPHORE, &g);
    if (fd < 0) return fd;
    g->u.ev.compte = (uint32_t)depart;
    g->u.ev.semaphore = drapeaux & EFD_SEMAPHORE;
    return fd;
}

/* ---------- timerfd : les echeances passees se comptent a la lecture ---------- */
long sys_timerfd_create(int horloge, int drapeaux)
{
    struct gnufd *g;
    if (horloge != HORLOGE_REELLE && horloge != HORLOGE_MONOTONE) return -EINVAL;
    long fd = gl_nouveau(GL_TIMERFD, drapeaux, &g);
    if (fd >= 0) g->u.tm.horloge = horloge;
    return fd;
}

static struct minuteur reste(struct gnufd *g)
{
    uint64_t fin = g->u.tm.fin, p = g->u.tm.periode;
    if (fin && tics >= fin) fin = p ? fin + echeances(g) * p : 0;
    return (struct minuteur){ fin ? (long)(fin - tics) : 0, (long)p };
}

long sys_timerfd_settime(int fd, int drapeaux, uint64_t uneuf, uint64_t uancien)
{
    struct gnufd *g = gl_de(fd, GL_TIMERFD);
    struct minuteur neuf, ancien;
    if (!g) return fd_de(&courant->fd, fd) ? -EINVAL : -EBADF;
    if (drapeaux & ~TFD_ABSTIME) return -EINVAL;
    if (copie_de(&neuf, uneuf, sizeof neuf)) return -EFAULT;
    if (neuf.valeur < 0 || neuf.periode < 0 || neuf.valeur > 1L << 50 || neuf.periode > 1L << 50) return -EINVAL;
    ancien = reste(g);
    if (uancien && copie_vers(uancien, &ancien, sizeof ancien)) return -EFAULT;
    long v = neuf.valeur;
    g->u.tm.periode = (uint64_t)neuf.periode;
    if (!v) { g->u.tm.fin = 0; return 0; }
    if (drapeaux & TFD_ABSTIME) {                    /* l'horloge reelle est celle du demarrage (CMOS) */
        extern uint64_t heure_boot_tics;
        if (g->u.tm.horloge == HORLOGE_REELLE) v -= (long)heure_boot_tics;
    } else v += (long)tics;
    g->u.tm.fin = v > 0 ? (uint64_t)v : 1;
    return 0;
}

long sys_timerfd_gettime(int fd, uint64_t u)
{
    struct gnufd *g = gl_de(fd, GL_TIMERFD);
    if (!g) return fd_de(&courant->fd, fd) ? -EINVAL : -EBADF;
    struct minuteur s = reste(g);
    return copie_vers(u, &s, sizeof s) ? -EFAULT : 0;
}

/* ---------- signalfd : lit les signaux bloques en attente du lecteur ---------- */
/* le masque des signaux bloques n'existait pas dans le noyau : sys_masque l'ouvre aux programmes */
long sys_masque(unsigned m)
{
    long ancien = table.p[pid_courant].masque;
    proc_masque(m);
    return ancien;
}

long sys_signalfd(int fd, unsigned masque, int drapeaux)
{
    struct gnufd *g;
    masque &= ~(SIG(SKILL) | SIG(SSTOP));
    if (fd == -1) {
        long r = gl_nouveau(GL_SIGNALFD, drapeaux, &g);
        if (r >= 0) g->u.masque = masque;
        return r;
    }
    if (!(g = gl_de(fd, GL_SIGNALFD))) return fd_de(&courant->fd, fd) ? -EINVAL : -EBADF;
    g->u.masque = masque;
    return fd;
}

/* ---------- inotify ---------- */
static void depose(struct gnufd *g, int wd, unsigned masque, const char *nom)
{
    unsigned n = g->u.in.nombre;
    if (n == NEVT) return;
    if (n == NEVT - 1) wd = -1, masque = IN_Q_OVERFLOW, nom = "";
    else if (n) {                               /* identique au dernier : une seule fois */
        struct inotify_evt *d = &g->u.in.evt[(g->u.in.tete + n - 1) % NEVT];
        if (d->wd == wd && d->masque == masque && !strcmp(d->nom, nom)) return;
    }
    struct inotify_evt *e = &g->u.in.evt[(g->u.in.tete + n) % NEVT];
    memset(e, 0, sizeof *e);
    e->wd = wd; e->masque = masque;
    strlcpy(e->nom, nom, sizeof e->nom);
    g->u.in.nombre++;
    reveiller(g);
}

/* appele par le noyau ; MODIFY d'un fichier vaut aussi pour le dossier surveille qui le contient */
void inotify_note(struct vnode *v, unsigned masque, const char *nom)
{
    for (int i = 0; i < NGNUFD; i++) {
        struct gnufd *g = &gnufds[i];
        if (g->genre != GL_INOTIFY) continue;
        for (int w = 0; w < NSURV; w++) {
            struct vnode *s = g->u.in.surv[w];
            if (!s) continue;
            unsigned voulu = g->u.in.masque[w];
            if (s == v && (voulu & masque)) depose(g, w + 1, masque, nom);
            else if (s != v && (masque & voulu & IN_MODIFY) && s->rep && s->ops->cherche && s->ops->cherche(s, v->nom) == v)
                depose(g, w + 1, masque, v->nom);
            if (s == v && (masque & IN_DELETE_SELF)) { depose(g, w + 1, IN_IGNORED, ""); g->u.in.surv[w] = NULL; }
        }
    }
}

long sys_inotify_init(int drapeaux)
{
    struct gnufd *g;
    return gl_nouveau(GL_INOTIFY, drapeaux, &g);
}

long sys_inotify_add_watch(int fd, uint64_t uchemin, unsigned masque)
{
    struct gnufd *g = gl_de(fd, GL_INOTIFY);
    char t[96], p[96];
    if (!g) return fd_de(&courant->fd, fd) ? -EINVAL : -EBADF;
    if (!(masque & IN_ALL_EVENTS)) return -EINVAL;
    if (chaine_de(t, uchemin, sizeof t) <= 0) return -EFAULT;
    struct vnode *v = fs_chemin(courant->cwd, t, p, sizeof p) ? NULL : fs_vnode(p);
    if (!v) return -ENOENT;
    int libre = -1;
    for (int w = 0; w < NSURV; w++) {
        if (g->u.in.surv[w] == v) { g->u.in.masque[w] = masque; return w + 1; }
        if (!g->u.in.surv[w] && libre < 0) libre = w;
    }
    if (libre < 0) return -ENOSPC;
    g->u.in.surv[libre] = v; g->u.in.masque[libre] = masque;
    return libre + 1;
}

long sys_inotify_rm_watch(int fd, int wd)
{
    struct gnufd *g = gl_de(fd, GL_INOTIFY);
    if (!g) return fd_de(&courant->fd, fd) ? -EINVAL : -EBADF;
    if (wd < 1 || wd > NSURV || !g->u.in.surv[wd - 1]) return -EINVAL;
    g->u.in.surv[wd - 1] = NULL;
    depose(g, wd, IN_IGNORED, "");
    return 0;
}
