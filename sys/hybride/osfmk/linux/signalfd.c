/* signalfd : lire les signaux bloques ; et le masque qui les bloque */
#include "linux.h"

/* signalfd : un signal bloque en attente du lecteur, ou 0 */
int signal_pret(struct gnufd *g)
{
    unsigned m = table.p[pid_courant].attente & g->u.masque;
    for (int s = 1; s < NSIG_; s++) if (m & SIG(s)) return s;
    return 0;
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

