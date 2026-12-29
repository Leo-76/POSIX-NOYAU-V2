/* inotify : creations, suppressions et modifications */
#include "linux.h"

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
