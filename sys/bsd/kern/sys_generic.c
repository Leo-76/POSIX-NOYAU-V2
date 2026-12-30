/* read, write et leurs variantes, ioctl, select, pselect et poll (on reexamine les
   descripteurs a chaque tic) */
#include "k.h"
#include "../../dev/pilote.h"

static long read_fichier(struct file *f, u64 buf, u64 n)
{
    if (!user_ok(buf, n, 1)) return -EFAULT;
    if (f->kq) return -ENXIO;
    if (f->gl) return gl_lit(f, buf, n);
    if (f->pipe) return pipe_lit(f, buf, n);
    if (f->sock) return sock_lit(f, buf, n);
    struct inode *ip = f->ip;
    if (S_ISCHR(ip->mode)) return tty_de(ip->rdev, NULL) ? tty_lit(ip->rdev, buf, n, f->flags & O_NONBLOCK) : ip->rdev == 3 ? (memset((void *)buf, 0, n), (long)n) : ip->rdev >= RDEV_PILOTE ? pilote_lit(f, buf, n) : 0;
    if (S_ISDIR(ip->mode)) return -EISDIR;
    long r = inode_lit(ip, (void *)buf, f->off, n);
    f->off += r; ip->atime = maintenant();
    return r;
}
long sys_read(int fd, u64 buf, u64 n)
{
    struct file *f = fd_get(fd);
    if (!f || !lisible(f)) return -EBADF;
    f->refs++; moi->tenu = f;
    long r = read_fichier(f, buf, n);
    moi->tenu = NULL; file_lache(f);
    return r;
}
static long write_fichier(struct file *f, u64 buf, u64 n)
{
    if (!user_ok(buf, n, 0)) return -EFAULT;
    if (f->kq) return -ENXIO;
    if (f->gl) return gl_ecrit(f, buf, n);
    if (f->pipe) return pipe_ecrit(f, buf, n);
    if (f->sock) return sock_ecrit(f, buf, n);
    struct inode *ip = f->ip;
    if (S_ISCHR(ip->mode)) return tty_de(ip->rdev, NULL) ? tty_ecrit(ip->rdev, buf, n, f->flags & O_NONBLOCK) : ip->rdev >= RDEV_PILOTE ? pilote_ecrit(f, buf, n) : (long)n;
    if (f->flags & O_APPEND) f->off = ip->size;
    if (n && S_ISREG(ip->mode)) {           /* RLIMIT_FSIZE : ecriture partielle, puis SIGXFSZ */
        if (f->off >= cur->lim_fichier) { signal_envoie(cur, SIGXFSZ); return -EFBIG; }
        if (n > cur->lim_fichier - f->off) n = cur->lim_fichier - f->off;
    }
    long r = inode_ecrit(ip, (void *)buf, f->off, n);
    if (r > 0) f->off += r, droits_abaisse(ip);
    return r;
}
long sys_write(int fd, u64 buf, u64 n)
{
    struct file *f = fd_get(fd);
    if (!f || !ecrivable(f)) return -EBADF;
    f->refs++; moi->tenu = f;
    long r = write_fichier(f, buf, n);
    moi->tenu = NULL; file_lache(f);
    return r;
}
static int pret(struct file *f, int ecriture)
{
    if (f->gl) return (gl_etat(f) & (ecriture ? POLLOUT : POLLIN)) != 0;
    if (f->sock) return sock_poll(f->sock) >> (ecriture ? 1 : 0) & 1;
    struct pipe *p = f->pipe;
    if (f->kq) return 0;
    if (p) return ecriture ? !p->lecteurs || p->ecrit - p->lu < PIPE_BUF : p->lu != p->ecrit || !p->ecrivains;
    if (S_ISCHR(f->ip->mode)) return tty_pret(f->ip->rdev, ecriture);
    return 1;
}
long sys_select(u64 u)
{
    struct sel s; u64 voulu[3] = { 0, 0, 0 }, fin = 0, masque = 0;
    if (copyin(&s, u, sizeof s)) return -EFAULT;
    if (s.nfds < 0 || s.nfds > 1024) return -EINVAL;
    u64 *ens[3] = { s.lit, s.ecrit, s.except };
    u64 valides = s.nfds >= 64 ? ~0UL : (1UL << s.nfds) - 1;
    for (int k = 0; k < 3; k++) if (ens[k]) {
        if (copyin(&voulu[k], (u64)ens[k], 8)) return -EFAULT;
        voulu[k] &= valides;
    }
    for (int i = 0; i < 64; i++) if (((voulu[0] | voulu[1] | voulu[2]) >> i & 1) && !fd_get(i)) return -EBADF;
    if (s.delai) {
        struct timespec t;
        if (copyin(&t, (u64)s.delai, sizeof t)) return -EFAULT;
        if (t.tv_sec < 0 || t.tv_nsec < 0 || t.tv_nsec >= 1000000000) return -EINVAL;
        fin = tics + t.tv_sec * HZ + (t.tv_nsec + 1000000000 / HZ - 1) / (1000000000 / HZ);
    }
    if (s.masque) {
        if (copyin(&masque, (u64)s.masque, 8)) return -EFAULT;
        moi->masque_sauve = moi->bloques; moi->a_masque_sauve = 1;
        moi->bloques = masque & ~(BIT(SIGKILL) | BIT(SIGSTOP));
    }
    for (;;) {
        u64 trouve[3] = { 0, 0, 0 }; int n = 0;
        for (int k = 0; k < 2; k++) for (int i = 0; i < 64; i++)
            if ((voulu[k] >> i & 1) && (!fd_get(i) || pret(fd_get(i), k))) trouve[k] |= 1UL << i, n++;
        if (n || (s.delai && tics >= fin)) {
            for (int k = 0; k < 3; k++) if (ens[k] && copyout((u64)ens[k], &trouve[k], 8)) return -EFAULT;
            if (s.masque) moi->bloques = moi->masque_sauve, moi->a_masque_sauve = 0;
            return n;
        }
        moi->reveil = tics + 1;
        int coupe = dormir(&moi->reveil);
        moi->reveil = 0;
        if (coupe) return -EINTR;
    }
}
int poll_etat(struct file *f, int voulu)
{
    struct pipe *p = f->pipe;
    int r = 0;
    if (f->gl) r = gl_etat(f);
    else if (f->sock) {
        int s = sock_poll(f->sock);
        if (s & 1) r |= POLLIN | POLLRDNORM;
        if (s & 4) r |= POLLHUP;
        if (s & 8) r |= POLLERR;
        if (s & 2) r |= POLLOUT | POLLWRNORM;
    } else if (p) {
        int lecture = (f->flags & O_ACCMODE) != O_WRONLY, ecriture = (f->flags & O_ACCMODE) != O_RDONLY;
        if (lecture && p->lu != p->ecrit) r |= POLLIN | POLLRDNORM;
        if (lecture && !ecriture && !p->ecrivains) r |= POLLHUP;
        if (ecriture && !p->lecteurs) r |= POLLERR;
        else if (ecriture && p->ecrit - p->lu < PIPE_BUF) r |= POLLOUT | POLLWRNORM;
    } else if (!f->kq) {
        if (pret(f, 0)) r |= POLLIN | POLLRDNORM;
        if (pret(f, 1)) r |= POLLOUT | POLLWRNORM;
    }
    return r & (voulu | POLLERR | POLLHUP);
}
static long attend_poll(u64 u, u64 nb, int borne, u64 fin)
{
    struct pollfd v[OPEN_MAX * 2];
    if (nb > OPEN_MAX * 2) return -EINVAL;
    if (nb && copyin(v, u, nb * sizeof *v)) return -EFAULT;
    for (;;) {
        int n = 0;
        for (u64 i = 0; i < nb; i++) {
            struct file *f = v[i].fd >= 0 && v[i].fd < OPEN_MAX ? fd_get(v[i].fd) : NULL;
            v[i].revents = v[i].fd < 0 ? 0 : !f ? POLLNVAL : poll_etat(f, v[i].events);
            if (v[i].revents) n++;
        }
        if (n || (borne && tics >= fin)) {
            if (nb && copyout(u, v, nb * sizeof *v)) return -EFAULT;
            return n;
        }
        moi->reveil = tics + 1;
        int coupe = dormir(&moi->reveil);
        moi->reveil = 0;
        if (coupe) return -EINTR;
    }
}
long sys_poll(u64 u, u64 nb, i64 ms) { return attend_poll(u, nb, ms >= 0, ms > 0 ? tics + (ms * HZ + 999) / 1000 : tics); }
/* poll avec un delai en nanosecondes et un masque de signaux pose pendant l'attente */
long sys_ppoll(u64 u, u64 nb, u64 udelai, u64 umasque)
{
    u64 fin = 0, masque;
    if (udelai) {
        struct timespec t;
        if (copyin(&t, udelai, sizeof t)) return -EFAULT;
        if (t.tv_sec < 0 || t.tv_nsec < 0 || t.tv_nsec >= 1000000000) return -EINVAL;
        fin = tics + t.tv_sec * HZ + (t.tv_nsec + 1000000000 / HZ - 1) / (1000000000 / HZ);
    }
    if (umasque) {
        if (copyin(&masque, umasque, 8)) return -EFAULT;
        moi->masque_sauve = moi->bloques; moi->a_masque_sauve = 1;
        moi->bloques = masque & ~(BIT(SIGKILL) | BIT(SIGSTOP));
    }
    long r = attend_poll(u, nb, udelai != 0, fin);
    /* interrompu : le masque est rendu apres le gestionnaire */
    if (umasque && r != -EINTR) moi->bloques = moi->masque_sauve, moi->a_masque_sauve = 0;
    return r;
}

long generic_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    struct file *f; long r;
    switch (c->rax) {
    case SYS_read: return sys_read((int)a, b, d);
    case SYS_write: return sys_write((int)a, b, d);
    case SYS_pread: case SYS_pwrite: {      /* a la position r10, sans deplacer celle du fichier */
        if (!(f = fd_get((int)a))) return -EBADF;
        if (!f->ip || !S_ISREG(f->ip->mode)) return -ESPIPE;
        if ((long)c->r10 < 0) return -EINVAL;
        u64 avant = f->off; int fl = f->flags;
        f->off = c->r10; f->flags &= ~O_APPEND;
        r = c->rax == SYS_pread ? sys_read((int)a, b, d) : sys_write((int)a, b, d);
        f->off = avant; f->flags = fl;
        return r;
    }
    case SYS_ioctl:
        if (!(f = fd_get((int)a))) return -EBADF;
        if (f->sock) return sock_ioctl((int)b, d);
        if (!f->ip || !S_ISCHR(f->ip->mode)) return -ENOTTY;
        if (f->ip->rdev >= RDEV_PILOTE) return pilote_ioctl(f->ip->rdev, (int)b, d);
        return tty_ioctl(f->ip->rdev, (int)b, d);
    case SYS_select: return sys_select(a);
    case SYS_poll: return sys_poll(a, b, (i64)d);
    case SYS_ppoll: return sys_ppoll(a, b, d, c->r10);
    }
    return -ENOSYS;
}
