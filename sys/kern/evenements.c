/* eventfd, timerfd, signalfd et inotify : des descripteurs qu'on lit, et que
   poll, select, kevent et epoll savent attendre */
#include "linux.h"

struct gnufd gnufds[NGNUFD];

long gl_nouveau(int genre, int drapeaux, struct gnufd **g)
{
    if (drapeaux & ~(O_CLOEXEC | O_NONBLOCK)) return -EINVAL;
    int fd = fd_libre(0);
    if (fd < 0) return fd;
    for (int i = 0; i < NGNUFD; i++) if (!gnufds[i].genre) {
        struct file *f = file_alloue();
        if (!f) return -ENFILE;
        memset(&gnufds[i], 0, sizeof gnufds[i]);
        gnufds[i].genre = genre;
        f->gl = &gnufds[i];
        f->flags = O_RDWR | (drapeaux & O_NONBLOCK);
        cur->fd[fd] = f;
        if (drapeaux & O_CLOEXEC) cur->cloexec |= 1u << fd;
        *g = &gnufds[i];
        return fd;
    }
    return -ENFILE;
}

struct gnufd *gl_de(int fd, int genre)
{
    struct file *f = fd_get(fd);
    return f && f->gl && f->gl->genre == genre ? f->gl : NULL;
}

int gl_patiente(void)
{
    moi->reveil = tics + 1;
    int coupe = dormir(&moi->reveil);
    moi->reveil = 0;
    return coupe;
}

void gl_fichier_fin(struct file *f)
{
    epoll_oublie(f);
    flock_oublie(f);
    if (f->gl) f->gl->genre = GL_LIBRE, f->gl = NULL;
}

/* ---------- eventfd ---------- */
long sys_eventfd(u64 depart, int drapeaux)
{
    struct gnufd *g;
    long fd = gl_nouveau(GL_EVENTFD, drapeaux & ~EFD_SEMAPHORE, &g);
    if (fd < 0) return fd;
    g->u.ev.compte = (u32)depart;
    g->u.ev.semaphore = drapeaux & EFD_SEMAPHORE;
    return fd;
}

/* ---------- timerfd : les echeances passees se comptent a la lecture ---------- */
#define NS_TIC (1000000000 / HZ)

static u64 echeances(struct gnufd *g)
{
    if (!g->u.tm.fin || tics < g->u.tm.fin) return 0;
    return g->u.tm.periode ? (tics - g->u.tm.fin) / g->u.tm.periode + 1 : 1;
}

static void consomme(struct gnufd *g, u64 n)
{
    if (g->u.tm.periode) g->u.tm.fin += n * g->u.tm.periode;
    else g->u.tm.fin = 0;
}

long sys_timerfd_create(int horloge, int drapeaux)
{
    struct gnufd *g;
    if (horloge != 0 && horloge != 1) return -EINVAL;   /* temps reel, monotone */
    long fd = gl_nouveau(GL_TIMERFD, drapeaux, &g);
    if (fd >= 0) g->u.tm.horloge = horloge;
    return fd;
}

static void reste(struct gnufd *g, struct itimerspec *s)
{
    u64 fin = g->u.tm.fin, p = g->u.tm.periode;
    if (fin && tics >= fin) fin = p ? fin + echeances(g) * p : 0;
    u64 r = fin ? fin - tics : 0;
    s->it_value.tv_sec = r / HZ; s->it_value.tv_nsec = r % HZ * NS_TIC;
    s->it_interval.tv_sec = p / HZ; s->it_interval.tv_nsec = p % HZ * NS_TIC;
}

static int duree_fausse(const struct timespec *t) { return t->tv_sec < 0 || t->tv_sec > 100000000000L || t->tv_nsec < 0 || t->tv_nsec >= 1000000000; }

long sys_timerfd_settime(int fd, int drapeaux, u64 uneuf, u64 uancien)
{
    struct gnufd *g = gl_de(fd, GL_TIMERFD);
    struct itimerspec neuf, ancien;
    if (!g) return fd_get(fd) ? -EINVAL : -EBADF;
    if (drapeaux & ~TFD_TIMER_ABSTIME) return -EINVAL;
    if (copyin(&neuf, uneuf, sizeof neuf)) return -EFAULT;
    if (duree_fausse(&neuf.it_value) || duree_fausse(&neuf.it_interval)) return -EINVAL;
    reste(g, &ancien);
    if (uancien && copyout(uancien, &ancien, sizeof ancien)) return -EFAULT;
    long v = neuf.it_value.tv_sec * HZ + (neuf.it_value.tv_nsec + NS_TIC - 1) / NS_TIC;
    g->u.tm.periode = neuf.it_interval.tv_sec * HZ + (neuf.it_interval.tv_nsec + NS_TIC - 1) / NS_TIC;
    if (!v) { g->u.tm.fin = 0; return 0; }
    if (drapeaux & TFD_TIMER_ABSTIME) {
        if (!g->u.tm.horloge) v -= heure_boot * HZ + heure_frac;   /* l'heure changee ensuite n'est pas suivie */
    } else v += tics;
    g->u.tm.fin = v > 0 ? (u64)v : 1;
    return 0;
}

long sys_timerfd_gettime(int fd, u64 u)
{
    struct gnufd *g = gl_de(fd, GL_TIMERFD);
    struct itimerspec s;
    if (!g) return fd_get(fd) ? -EINVAL : -EBADF;
    reste(g, &s);
    return copyout(u, &s, sizeof s) ? -EFAULT : 0;
}

/* ---------- signalfd : lit les signaux bloques en attente du lecteur ---------- */
static int signal_pret(struct gnufd *g)
{
    u64 m = (moi->pending | cur->pending) & g->u.masque;
    for (int s = 1; s < NSIG; s++) if (m & BIT(s)) return s;
    return 0;
}

long sys_signalfd(int fd, u64 umasque, int drapeaux)
{
    u64 m;
    struct gnufd *g;
    if (copyin(&m, umasque, 8)) return -EFAULT;
    m &= ~(BIT(SIGKILL) | BIT(SIGSTOP));
    if (fd == -1) {
        long r = gl_nouveau(GL_SIGNALFD, drapeaux, &g);
        if (r >= 0) g->u.masque = m;
        return r;
    }
    if (!(g = gl_de(fd, GL_SIGNALFD))) return fd_get(fd) ? -EINVAL : -EBADF;
    g->u.masque = m;
    return fd;
}

/* ---------- inotify ---------- */
static void depose(struct gnufd *g, int wd, u32 masque, const char *nom)
{
    u32 n = g->u.in.nombre;
    if (n == NEVT) return;
    if (n == NEVT - 1) wd = -1, masque = IN_Q_OVERFLOW, nom = "";
    else if (n) {                               /* identique au dernier : une seule fois */
        u32 d = (g->u.in.tete + n - 1) % NEVT;
        if (g->u.in.evt[d].wd == wd && g->u.in.evt[d].masque == masque && !strcmp(g->u.in.evt[d].nom, nom)) return;
    }
    u32 k = (g->u.in.tete + n) % NEVT;
    g->u.in.evt[k].wd = wd; g->u.in.evt[k].masque = masque;
    strlcpy(g->u.in.evt[k].nom, nom, sizeof g->u.in.evt[k].nom);
    g->u.in.nombre++;
}

/* le nom de ip dans le dossier d, s'il y est */
static int nom_dans(struct inode *d, struct inode *ip, char *nom)
{
    struct { u32 ino; char nom[NAME_MAX + 1]; } e;
    for (u64 o = 0; o < d->size; o += sizeof e) {
        inode_lit(d, &e, o, sizeof e);
        if (e.ino == ip->ino && strcmp(e.nom, ".") && strcmp(e.nom, "..")) { strlcpy(nom, e.nom, NAME_MAX + 1); return 1; }
    }
    return 0;
}

/* appele par le systeme de fichiers ; MODIFY d'un fichier vaut aussi pour le dossier surveille qui le contient */
void inotify_note(struct inode *ip, u32 masque, const char *nom)
{
    for (int i = 0; i < NGNUFD; i++) {
        struct gnufd *g = &gnufds[i];
        if (g->genre != GL_INOTIFY) continue;
        for (int w = 0; w < NSURV; w++) {
            struct inode *s = g->u.in.surv[w].ip;
            if (!s || s->ino != g->u.in.surv[w].ino) continue;
            u32 voulu = g->u.in.surv[w].masque;
            char dedans[NAME_MAX + 1];
            if (s == ip && (voulu & masque & IN_ALL_EVENTS)) depose(g, w + 1, masque, nom);
            else if (s != ip && (masque & IN_MODIFY) && (voulu & IN_MODIFY) && S_ISDIR(s->mode) && nom_dans(s, ip, dedans))
                depose(g, w + 1, masque, dedans);
            if (s == ip && (masque & IN_DELETE_SELF)) { depose(g, w + 1, IN_IGNORED, ""); g->u.in.surv[w].ip = NULL; }
        }
    }
}

long sys_inotify_init(int drapeaux)
{
    struct gnufd *g;
    return gl_nouveau(GL_INOTIFY, drapeaux, &g);
}

long sys_inotify_add_watch(int fd, u64 uchemin, u32 masque)
{
    struct gnufd *g = gl_de(fd, GL_INOTIFY);
    char p[PATH_MAX];
    struct inode *ip;
    long r;
    if (!g) return fd_get(fd) ? -EINVAL : -EBADF;
    if (!(masque & IN_ALL_EVENTS)) return -EINVAL;
    if ((r = copyinstr(p, uchemin, sizeof p)) < 0) return r;
    if ((r = namei(p, &ip)) || (r = permission(ip, R_OK))) return r;
    int libre = -1;
    for (int w = 0; w < NSURV; w++) {
        if (g->u.in.surv[w].ip == ip && g->u.in.surv[w].ino == ip->ino) { g->u.in.surv[w].masque = masque; return w + 1; }
        if (!g->u.in.surv[w].ip && libre < 0) libre = w;
    }
    if (libre < 0) return -ENOSPC;
    g->u.in.surv[libre].ip = ip; g->u.in.surv[libre].ino = ip->ino; g->u.in.surv[libre].masque = masque;
    return libre + 1;
}

long sys_inotify_rm_watch(int fd, int wd)
{
    struct gnufd *g = gl_de(fd, GL_INOTIFY);
    if (!g) return fd_get(fd) ? -EINVAL : -EBADF;
    if (wd < 1 || wd > NSURV || !g->u.in.surv[wd - 1].ip) return -EINVAL;
    g->u.in.surv[wd - 1].ip = NULL;
    depose(g, wd, IN_IGNORED, "");
    return 0;
}

/* ---------- lecture, ecriture, etat ---------- */
int gl_etat(struct file *f)
{
    struct gnufd *g = f->gl;
    switch (g->genre) {
    case GL_EVENTFD: return (g->u.ev.compte ? POLLIN : 0) | (g->u.ev.compte < ~0UL - 1 ? POLLOUT : 0);
    case GL_TIMERFD: return echeances(g) ? POLLIN : 0;
    case GL_SIGNALFD: return signal_pret(g) ? POLLIN : 0;
    case GL_INOTIFY: return g->u.in.nombre ? POLLIN : 0;
    case GL_PIDFD: return pidfd_fini(g) ? POLLIN : 0;
    }
    return 0;       /* un epoll ne s'attend pas lui-meme */
}

/* rend le nombre d'octets lus, 0 s'il n'y a encore rien */
static long lit_ce_qui_est_la(struct gnufd *g, u64 buf, u64 n)
{
    if (g->genre == GL_PIDFD) return -EINVAL;           /* un pidfd s'attend, il ne se lit pas */
    if (g->genre == GL_EVENTFD || g->genre == GL_TIMERFD) {
        if (n < 8) return -EINVAL;
        u64 v = g->genre == GL_TIMERFD ? echeances(g) : g->u.ev.compte && g->u.ev.semaphore ? 1 : g->u.ev.compte;
        if (!v) return 0;
        if (copyout(buf, &v, 8)) return -EFAULT;
        if (g->genre == GL_TIMERFD) consomme(g, v);
        else g->u.ev.compte -= v;
        return 8;
    }
    if (g->genre == GL_SIGNALFD) {
        u64 fait = 0;
        int s;
        if (n < sizeof(struct signalfd_siginfo)) return -EINVAL;
        while (fait + sizeof(struct signalfd_siginfo) <= n && (s = signal_pret(g))) {
            siginfo_t i; struct signalfd_siginfo o;
            signal_prend(moi, s, &i);
            memset(&o, 0, sizeof o);
            o.ssi_signo = s; o.ssi_code = i.si_code; o.ssi_pid = i.si_pid; o.ssi_uid = i.si_uid;
            o.ssi_status = i.si_status; o.ssi_int = i.si_value.sival_int; o.ssi_ptr = (u64)i.si_value.sival_ptr;
            if (copyout(buf + fait, &o, sizeof o)) return -EFAULT;
            fait += sizeof o;
        }
        return (long)fait;
    }
    if (g->genre == GL_INOTIFY) {
        u64 fait = 0;
        while (g->u.in.nombre) {
            u32 k = g->u.in.tete;
            struct { int wd; u32 mask, cookie, len; char name[NAME_MAX + 5]; } e;
            memset(&e, 0, sizeof e);
            e.wd = g->u.in.evt[k].wd; e.mask = g->u.in.evt[k].masque;
            if (g->u.in.evt[k].nom[0]) {
                strlcpy(e.name, g->u.in.evt[k].nom, sizeof e.name);
                e.len = (strlen(e.name) + 16) & ~15UL;
            }
            u64 t = 16 + e.len;
            if (fait + t > n) return fait ? (long)fait : -EINVAL;
            if (copyout(buf + fait, &e, t)) return -EFAULT;
            fait += t;
            g->u.in.tete = (k + 1) % NEVT; g->u.in.nombre--;
        }
        return (long)fait;
    }
    return -EINVAL;
}

long gl_lit(struct file *f, u64 buf, u64 n)
{
    for (;;) {
        long r = lit_ce_qui_est_la(f->gl, buf, n);
        if (r) return r;
        if (f->flags & O_NONBLOCK) return -EAGAIN;
        if (gl_patiente()) return -ERESTART;
    }
}

long gl_ecrit(struct file *f, u64 buf, u64 n)
{
    struct gnufd *g = f->gl;
    u64 v;
    if (g->genre != GL_EVENTFD || n < 8) return -EINVAL;
    if (copyin(&v, buf, 8)) return -EFAULT;
    if (v == ~0UL) return -EINVAL;
    while (v > ~0UL - 1 - g->u.ev.compte) {
        if (f->flags & O_NONBLOCK) return -EAGAIN;
        if (gl_patiente()) return -ERESTART;
    }
    g->u.ev.compte += v;
    return 8;
}
