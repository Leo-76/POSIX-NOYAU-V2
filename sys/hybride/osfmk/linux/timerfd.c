/* timerfd : les echeances passees se comptent a la lecture */
#include "linux.h"

uint64_t echeances(struct gnufd *g)
{
    if (!g->u.tm.fin || tics < g->u.tm.fin) return 0;
    return g->u.tm.periode ? (tics - g->u.tm.fin) / g->u.tm.periode + 1 : 1;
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

