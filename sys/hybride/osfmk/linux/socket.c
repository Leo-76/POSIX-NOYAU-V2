/* sendmmsg et recvmmsg : plusieurs messages en un appel, sur les sockets locales (et les tubes) */
#include "linux.h"

static long plusieurs(int d, uint64_t v, unsigned nb, int drapeaux, int envoi)
{
    struct fichier *f = fd_de(&courant->fd, d);
    unsigned i;
    long r = 0;
    if (!f || !f->v->ops->pret) return -EBADF;
    if (nb > 64) nb = 64;
    for (i = 0; i < nb; i++) {
        uint64_t ici = v + i * sizeof(struct msg_multi);
        struct msg_multi m;
        if (copie_de(&m, ici, sizeof m)) { r = -EFAULT; break; }
        if (m.taille > 4096 || esp_verifie(courant->esp, (uint64_t)m.base, m.taille, !envoi)) { r = -EFAULT; break; }
        for (;;) {
            r = envoi ? fd_ecrit(&courant->fd, d, m.base, m.taille) : fd_lit(&courant->fd, d, m.base, m.taille);
            if (r != -2 || drapeaux & MSG_DONTWAIT || f->mode & F_NONBLOQ) break;
            patiente();
        }
        if (r == -2) { r = -EAGAIN; break; }
        if (r < 0) { r = -EINVAL; break; }
        m.fait = (unsigned long)r;
        if (copie_vers(ici, &m, sizeof m)) { r = -EFAULT; break; }
        if (!r && !envoi) break;                             /* fin de flux */
        if (drapeaux & MSG_WAITFORONE) drapeaux |= MSG_DONTWAIT;
    }
    return i ? (long)i : r < 0 ? r : 0;
}

long sys_sendmmsg(int d, uint64_t v, unsigned nb, int drapeaux) { return plusieurs(d, v, nb, drapeaux, 1); }
long sys_recvmmsg(int d, uint64_t v, unsigned nb, int drapeaux) { return plusieurs(d, v, nb, drapeaux, 0); }
