/* epoll : une liste de descripteurs suivie par le noyau (mode « niveau » et
   EPOLLONESHOT ; pas d'EPOLLET). Les mots partages s'attendent par futex ou gsync. */
#include "linux.h"

long sys_epoll_create(int drapeaux)
{
    struct gnufd *g;
    if (drapeaux & ~EPOLL_CLOEXEC) return -EINVAL;
    return gl_nouveau(GL_EPOLL, drapeaux, &g);
}

/* un fichier ferme pour de bon sort de toutes les listes */
void epoll_oublie(struct file *f)
{
    for (int i = 0; i < NGNUFD; i++) if (gnufds[i].genre == GL_EPOLL)
        for (int k = 0; k < NSUIVI; k++) if (gnufds[i].u.ep.s[k].f == f) gnufds[i].u.ep.s[k].f = NULL;
}

long sys_epoll_ctl(int epfd, int op, int fd, u64 u)
{
    struct gnufd *g = gl_de(epfd, GL_EPOLL);
    struct file *f = fd_get(fd);
    struct epoll_event e = { 0, { 0 } };
    if (!g) return fd_get(epfd) ? -EINVAL : -EBADF;
    if (!f) return -EBADF;
    if (f->gl && f->gl->genre == GL_EPOLL) return -EINVAL;
    if (!f->pipe && !f->sock && !f->gl && f->ip && !S_ISCHR(f->ip->mode)) return -EPERM;   /* fichiers ordinaires et dossiers */
    if (op != EPOLL_CTL_DEL) {
        if (copyin(&e, u, sizeof e)) return -EFAULT;
        if (e.events & ~(EPOLLIN | EPOLLOUT | EPOLLERR | EPOLLHUP | EPOLLONESHOT)) return -EINVAL;
    }
    int ici = -1, libre = -1;
    for (int k = 0; k < NSUIVI; k++) {
        if (g->u.ep.s[k].f == f && g->u.ep.s[k].fd == fd) ici = k;
        else if (!g->u.ep.s[k].f && libre < 0) libre = k;
    }
    if (op == EPOLL_CTL_ADD) {
        if (ici >= 0) return -EEXIST;
        if (libre < 0) return -ENOSPC;
        ici = libre;
    } else if (op == EPOLL_CTL_MOD || op == EPOLL_CTL_DEL) {
        if (ici < 0) return -ENOENT;
    } else return -EINVAL;
    g->u.ep.s[ici].f = op == EPOLL_CTL_DEL ? NULL : f;
    g->u.ep.s[ici].fd = fd; g->u.ep.s[ici].e = e; g->u.ep.s[ici].eteint = 0;
    return 0;
}

long sys_epoll_wait(int epfd, u64 u, int max, int ms)
{
    struct gnufd *g = gl_de(epfd, GL_EPOLL);
    if (!g) return fd_get(epfd) ? -EINVAL : -EBADF;
    if (max <= 0) return -EINVAL;
    u64 fin = ms > 0 ? tics + ((u64)ms * HZ + 999) / 1000 : tics;
    for (;;) {
        int n = 0;
        for (int k = 0; k < NSUIVI && n < max; k++) {
            struct file *f = g->u.ep.s[k].f;
            if (!f || g->u.ep.s[k].eteint) continue;
            int r = poll_etat(f, g->u.ep.s[k].e.events & (EPOLLIN | EPOLLOUT));
            if (!r) continue;
            struct epoll_event e = { (unsigned)r, g->u.ep.s[k].e.data };
            if (copyout(u + n * sizeof e, &e, sizeof e)) return -EFAULT;
            if (g->u.ep.s[k].e.events & EPOLLONESHOT) g->u.ep.s[k].eteint = 1;
            n++;
        }
        if (n || (ms >= 0 && tics >= fin)) return n;
        if (gl_patiente()) return -EINTR;
    }
}
