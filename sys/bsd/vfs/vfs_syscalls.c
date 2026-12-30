/* Appels sur les fichiers et les systemes de fichiers : ouvrir, decrire, creer, renommer, droits, dates */
#include "k.h"
#include "vfs.h"
#include "../../dev/pilote.h"

static long remplit_stat(struct inode *ip, struct file *f, u64 u)
{
    struct stat s;
    memset(&s, 0, sizeof s);
    if (!ip) { s.st_mode = S_IFIFO | 0600; s.st_size = f->pipe->ecrit - f->pipe->lu; }
    else {
        s.st_dev = 1 + ip->disque; s.st_ino = ip->ino; s.st_mode = ip->mode; s.st_nlink = ip->nlink; s.st_uid = ip->uid;
        s.st_gid = ip->gid; s.st_rdev = ip->rdev; s.st_size = ip->size;
        s.st_atime = ip->atime; s.st_mtime = ip->mtime; s.st_ctime = ip->ctime;
    }
    return copyout(u, &s, sizeof s);
}
static long proprietaire(struct inode *ip) { return cur->euid == 0 || cur->euid == ip->uid ? 0 : -EPERM; }
static long change_proprietaire(struct inode *ip, u32 uid, u32 gid)
{
    if (cur->euid && (cur->euid != ip->uid || (uid != ~0u && uid != ip->uid) || (gid != ~0u && !membre(gid)))) return -EPERM;
    if (uid != ~0u) ip->uid = uid;
    if (gid != ~0u) ip->gid = gid;
    if (cur->euid) ip->mode &= ~(S_ISUID | S_ISGID);
    ip->ctime = maintenant();
    disque_inode(ip);
    return 0;
}
/* le bit set-gid n'est pas donne a qui n'est pas du groupe du fichier */
static u32 mode_permis(struct inode *ip, u64 mode)
{
    if (cur->euid && !membre(ip->gid)) mode &= ~(u64)S_ISGID;
    return mode & 07777;
}
static long systeme_etat(struct inode *ip, u64 u)
{
    struct statvfs s;
    memset(&s, 0, sizeof s);
    s.f_bsize = s.f_frsize = PAGE; s.f_namemax = NAME_MAX; s.f_fsid = 1 + ip->disque;
    if (ip->disque) disque_etat(&s.f_blocks, &s.f_bfree, &s.f_files, &s.f_ffree);
    else {                      /* systeme en memoire : il partage la memoire libre avec les programmes */
        s.f_blocks = pages_totales(); s.f_bfree = pages_libres(); s.f_files = NRAM + NRAM_SUP;
        for (int i = 0; i < NINODE; i++)
            if (i < NRAM || i >= NRAM + NDISQUE_MAX) s.f_ffree += !inode_numero(i + 1)->utilise;
    }
    s.f_bavail = s.f_bfree; s.f_favail = s.f_ffree;
    return copyout(u, &s, sizeof s);
}
static long changes_de_temps(struct cadre *c)
{
    struct inode *ip; long r;
    struct timespec t[2] = { { 0, UTIME_NOW }, { 0, UTIME_NOW } };
    if (c->rdx && copyin(t, c->rdx, sizeof t)) return -EFAULT;
    for (int k = 0; k < 2; k++)
        if (t[k].tv_nsec != UTIME_NOW && t[k].tv_nsec != UTIME_OMIT && (t[k].tv_nsec < 0 || t[k].tv_nsec >= 1000000000)) return -EINVAL;
    if (!c->rsi) {                          /* futimens : le fichier ouvert */
        struct file *f = fd_get((int)c->rdi);
        if (!f) return -EBADF;
        if (!(ip = f->ip)) return -EINVAL;
    } else {
        CHEMIN(p, c->rsi);
        if ((r = c->r10 & AT_SYMLINK_NOFOLLOW ? lnamei(p, &ip) : namei(p, &ip))) return r;
    }
    if (t[0].tv_nsec == UTIME_OMIT && t[1].tv_nsec == UTIME_OMIT) return 0;
    if (t[0].tv_nsec == UTIME_NOW && t[1].tv_nsec == UTIME_NOW) { if (proprietaire(ip) && (r = permission(ip, W_OK))) return r; }
    else if ((r = proprietaire(ip))) return r;
    /* les dates des fichiers sont en secondes entieres */
    if (t[0].tv_nsec != UTIME_OMIT) ip->atime = t[0].tv_nsec == UTIME_NOW ? maintenant() : t[0].tv_sec;
    if (t[1].tv_nsec != UTIME_OMIT) ip->mtime = t[1].tv_nsec == UTIME_NOW ? maintenant() : t[1].tv_sec;
    ip->ctime = maintenant();
    disque_inode(ip);
    return 0;
}

static long appel_at_corps(struct cadre *c)
{
    struct cadre d = *c; long r; struct inode *ip;
    u64 a = c->rdi, b = c->rsi, e = c->rdx, f = c->r10, g = c->r8;
    /* le chemin relatif au repertoire courant : l'appel ordinaire fait le reste */
#define ORDINAIRE(numero, x, y, z) (d.rax = (numero), d.rdi = (x), d.rsi = (y), d.rdx = (z), appel(&d))
#define DEPART(k, dfd, chem) do { if ((r = depart_de(dfd, chem, &cur->at_base[k]))) return r; } while (0)
    switch (c->rax) {
    case SYS_openat: DEPART(0, a, b); return ORDINAIRE(SYS_open, b, e, f);
    case SYS_mkdirat: DEPART(0, a, b); return ORDINAIRE(SYS_mkdir, b, e, 0);
    case SYS_mknodat: DEPART(0, a, b); return ORDINAIRE(SYS_mknod, b, e, f);
    case SYS_fstatat:
        if (f & ~(u64)AT_SYMLINK_NOFOLLOW) return -EINVAL;
        DEPART(0, a, b); return ORDINAIRE(f ? SYS_lstat : SYS_stat, b, e, 0);
    case SYS_unlinkat:
        if (e & ~(u64)AT_REMOVEDIR) return -EINVAL;
        DEPART(0, a, b); return ORDINAIRE(e ? SYS_rmdir : SYS_unlink, b, 0, 0);
    case SYS_readlinkat: DEPART(0, a, b); return ORDINAIRE(SYS_readlink, b, e, f);
    case SYS_symlinkat: {
        DEPART(0, b, e);
        CHEMIN(cible_, a);                  /* le contenu du lien n'est pas resolu : */
        cur->at_n = 0;                      /* la premiere base vaut pour le chemin qui suit */
        CHEMIN(p, e);
        return fs_symlink(cible_, p);
    }
    case SYS_renameat: DEPART(0, a, b); DEPART(1, e, f); return ORDINAIRE(SYS_rename, b, f, 0);
    case SYS_linkat: {
        if (g & ~(u64)AT_SYMLINK_FOLLOW) return -EINVAL;
        DEPART(0, a, b); DEPART(1, e, f);
        CHEMIN(p, b); CHEMIN(q, f);
        char suivi[PATH_MAX];
        if (g && (r = fs_suit_final(p, suivi))) return r;
        return fs_link(g ? suivi : p, q);
    }
    case SYS_fchownat:
        if (g & ~(u64)AT_SYMLINK_NOFOLLOW) return -EINVAL;
        DEPART(0, a, b); return ORDINAIRE(g ? SYS_lchown : SYS_chown, b, e, f);
    case SYS_fchmodat: {
        if (f & ~(u64)AT_SYMLINK_NOFOLLOW) return -EINVAL;
        DEPART(0, a, b);
        if (f) {
            CHEMIN(p, b);
            if ((r = lnamei(p, &ip))) return r;
            if (S_ISLNK(ip->mode)) return -ENOTSUP;
            cur->at_n = 0;
        }
        return ORDINAIRE(SYS_chmod, b, e, 0);
    }
    case SYS_faccessat:
        if (f & ~(u64)AT_EACCESS) return -EINVAL;
        DEPART(0, a, b);
        if (!f) return ORDINAIRE(SYS_access, b, e, 0);
        {
            CHEMIN(p, b);
            if (e & ~7ull) return -EINVAL;
            if ((r = namei(p, &ip))) return r;
            return e ? permission(ip, (int)e) : 0;
        }
    case SYS_utimensat: if (b) DEPART(0, a, b); return changes_de_temps(c);
    }
    return -ENOSYS;
#undef ORDINAIRE
#undef DEPART
}

static long appel_at(struct cadre *c)
{
    cur->at_base[0] = cur->at_base[1] = NULL; cur->at_chemin[0] = cur->at_chemin[1] = NULL; cur->at_n = 0;
    long r = appel_at_corps(c);
    cur->at_base[0] = cur->at_base[1] = NULL; cur->at_chemin[0] = cur->at_chemin[1] = NULL;
    return r;
}

/* ouverture d'une FIFO : bloque jusqu'a la presence de l'autre extremite */
static int fifo_ouvre(struct file *f, struct inode *ip)
{
    if (!ip->pipe && !(ip->pipe = pipe_alloue())) return -ENFILE;
    struct pipe *p = f->pipe = ip->pipe;
    int mode = f->flags & O_ACCMODE;
    if (mode != O_WRONLY) p->lecteurs++, p->ouv_l++;
    if (mode != O_RDONLY) p->ecrivains++, p->ouv_e++;
    reveiller(p);
    if (mode == O_RDWR) return 0;
    if (f->flags & O_NONBLOCK) return mode == O_WRONLY && !p->lecteurs ? -ENXIO : 0;
    u32 vu = mode == O_RDONLY ? p->ouv_e : p->ouv_l;
    while (!(mode == O_RDONLY ? p->ecrivains : p->lecteurs) && vu == (mode == O_RDONLY ? p->ouv_e : p->ouv_l))
        if (dormir(p)) return -ERESTART;
    return 0;
}

long sys_open(const char *chemin, int flags, u32 mode)
{
    struct inode *ip; int r, cree = 0;
    int fd = fd_libre(0);
    if (fd < 0) return fd;
    char but[PATH_MAX];
    if (flags & (O_NOFOLLOW | O_EXCL)) {
        r = lnamei(chemin, &ip);
        if (!r && S_ISLNK(ip->mode) && !(flags & O_CREAT)) return -ELOOP;
        if (!r && S_ISLNK(ip->mode) && !(flags & O_EXCL)) return -ELOOP;
    } else {
        if ((flags & O_CREAT) && (r = fs_suit_final(chemin, but))) return r;
        if (flags & O_CREAT) chemin = but;
        r = namei(chemin, &ip);
    }
    if (r == -ENOENT && (flags & O_CREAT)) {
        if ((r = fs_cree(chemin, S_IFREG | (mode & 07777 & ~cur->umask), 0, &ip))) return r;
        cree = 1;
    } else if (r) return r;
    else if ((flags & O_CREAT) && (flags & O_EXCL)) return -EEXIST;
    int acc = flags & O_ACCMODE;
    if (S_ISDIR(ip->mode) && (acc != O_RDONLY || (flags & O_CREAT))) return -EISDIR;
    if ((flags & O_DIRECTORY) && !S_ISDIR(ip->mode)) return -ENOTDIR;
    if (!cree && (r = permission(ip, acc == O_RDONLY ? R_OK : acc == O_WRONLY ? W_OK : R_OK | W_OK))) return r;
    if (S_ISSOCK(ip->mode)) return -ENXIO;          /* une prise ne s'ouvre pas */
    struct file *f = file_alloue();
    if (!f) return -ENFILE;
    f->flags = flags; f->ip = iget(ip);
    if (S_ISFIFO(ip->mode)) {
        if ((r = fifo_ouvre(f, ip))) { file_ferme(f); return r; }
    } else if (S_ISCHR(ip->mode)) {
        if ((r = ip->rdev == RDEV_PTMX ? pty_ouvre_maitre(f) : tty_ouvre(f, flags))) { file_ferme(f); return r; }
    } else if ((flags & O_TRUNC) && S_ISREG(ip->mode) && acc != O_RDONLY) { inode_tronque(ip, 0); droits_abaisse(ip); }
    cur->fd[fd] = f;
    if (flags & O_CLOEXEC) cur->cloexec |= 1u << fd; else cur->cloexec &= ~(1u << fd);
    return fd;
}

long sys_lseek(int fd, long d, int d_ou)
{
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    if (f->pipe || f->sock || f->kq || f->gl || (S_ISCHR(f->ip->mode) && !pilote_positionnable(f->ip->rdev))) return -ESPIPE;
    long base = d_ou == SEEK_SET ? 0 : d_ou == SEEK_CUR ? (long)f->off : d_ou == SEEK_END ? (long)f->ip->size : -1;
    if (base < 0 || base + d < 0) return -EINVAL;
    f->off = base + d;
    return (long)f->off;
}

long vfs_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx;
    struct inode *ip; struct file *f; long r;
    switch (c->rax) {
    case SYS_openat: case SYS_mkdirat: case SYS_mknodat: case SYS_fchownat: case SYS_fstatat: case SYS_unlinkat: case SYS_renameat:
    case SYS_linkat: case SYS_symlinkat: case SYS_readlinkat: case SYS_fchmodat: case SYS_faccessat: case SYS_utimensat:
        return appel_at(c);
    case SYS_fchdir: {
        if (!(f = fd_get((int)a))) return -EBADF;
        if (!(ip = f->ip) || !S_ISDIR(ip->mode)) return -ENOTDIR;
        if (!fs_sous_racine(ip)) return -EPERM;
        if ((r = permission(ip, X_OK))) return r;
        iget(ip); iput(cur->cwd); cur->cwd = ip;
        return 0;
    }
    case SYS_open: { CHEMIN(p, a); return sys_open(p, (int)b, (u32)d); }
    case SYS_stat: { CHEMIN(p, a); if ((r = namei(p, &ip))) return r; return remplit_stat(ip, NULL, b); }
    case SYS_lstat: { CHEMIN(p, a); if ((r = lnamei(p, &ip))) return r; return remplit_stat(ip, NULL, b); }
    case SYS_symlink: { CHEMIN(q, a); CHEMIN(p, b); return fs_symlink(q, p); }
    case SYS_readlink: {
        CHEMIN(p, a);
        if ((r = lnamei(p, &ip))) return r;
        if (!S_ISLNK(ip->mode) || !(long)d) return -EINVAL;
        u64 n = ip->size < d ? ip->size : d;
        if (!user_ok(b, n, 1)) return -EFAULT;
        inode_lit(ip, (void *)b, 0, n);
        return (long)n;
    }
    case SYS_fstat: if (!(f = fd_get((int)a))) return -EBADF; return remplit_stat(f->ip, f, b);
    case SYS_lseek: return sys_lseek((int)a, (long)b, (int)d);
    case SYS_access: {
        CHEMIN(p, a);
        /* access utilise l'identite reelle */
        u32 eu = cur->euid, eg = cur->egid;
        cur->euid = cur->uid; cur->egid = cur->gid;
        r = namei(p, &ip);
        if (!r && b) r = permission(ip, (int)b);
        cur->euid = eu; cur->egid = eg;
        return r;
    }
    case SYS_truncate: {
        CHEMIN(p, a);
        if ((r = namei(p, &ip))) return r;
        if (S_ISDIR(ip->mode)) return -EISDIR;
        if (!S_ISREG(ip->mode) || (long)b < 0) return -EINVAL;
        if ((r = permission(ip, W_OK))) return r;
        if (b > TAILLE_MAX) return -EFBIG;
        if (b > ip->size && b > cur->lim_fichier) { signal_envoie(cur, SIGXFSZ); return -EFBIG; }
        inode_tronque(ip, b); droits_abaisse(ip); return 0;
    }
    case SYS_ftruncate:
        if (!(f = fd_get((int)a))) return -EBADF;
        if (!f->ip || !S_ISREG(f->ip->mode) || (f->flags & O_ACCMODE) == O_RDONLY || (long)b < 0) return -EINVAL;
        if (b > TAILLE_MAX) return -EFBIG;
        if (b > f->ip->size && b > cur->lim_fichier) { signal_envoie(cur, SIGXFSZ); return -EFBIG; }
        inode_tronque(f->ip, b); droits_abaisse(f->ip); return 0;
    case SYS_getcwd: {
        char p[PATH_MAX];
        r = fs_getcwd(cur->cwd, p, b < PATH_MAX ? b : PATH_MAX);
        if (r < 0) return r;
        return copyout(a, p, r) ? -EFAULT : r;
    }
    case SYS_chdir: {
        CHEMIN(p, a);
        if ((r = namei(p, &ip))) return r;
        if (!S_ISDIR(ip->mode)) return -ENOTDIR;
        if ((r = permission(ip, X_OK))) return r;
        iget(ip); iput(cur->cwd); cur->cwd = ip;
        return 0;
    }
    case SYS_chroot: {
        CHEMIN(p, a);
        if (cur->euid) return -EPERM;
        if ((r = namei(p, &ip))) return r;
        if (!S_ISDIR(ip->mode)) return -ENOTDIR;
        iget(ip);
        if (cur->prac) iput(cur->prac);
        cur->prac = ip;
        if (!fs_sous_racine(cur->cwd)) { iput(cur->cwd); cur->cwd = iget(ip); }     /* rien ne reste dehors */
        return 0;
    }
    case SYS_rename: { CHEMIN(p, a); CHEMIN(q, b); return fs_rename(p, q); }
    case SYS_link: { CHEMIN(p, a); CHEMIN(q, b); return fs_link(p, q); }
    case SYS_mkdir: { CHEMIN(p, a); return fs_mkdir(p, b & 07777 & ~cur->umask); }
    case SYS_rmdir: { CHEMIN(p, a); return fs_rmdir(p); }
    case SYS_unlink: { CHEMIN(p, a); return fs_unlink(p); }
    case SYS_mount: return cur->euid ? -EPERM : fs_monte();
    case SYS_umount: return cur->euid ? -EPERM : fs_demonte();
    case SYS_mknod: {
        CHEMIN(p, a);
        if (!S_ISFIFO(b) && !S_ISREG(b) && !S_ISCHR(b)) return -EINVAL;
        if (S_ISCHR(b) && cur->euid) return -EPERM;
        return fs_cree(p, (u32)b & ~cur->umask, (u32)d, NULL);
    }
    case SYS_chmod: {
        CHEMIN(p, a);
        if ((r = namei(p, &ip)) || (r = proprietaire(ip))) return r;
        ip->mode = (ip->mode & S_IFMT) | mode_permis(ip, b); ip->ctime = maintenant(); mmap_protege(ip);
        disque_inode(ip);
        return 0;
    }
    case SYS_fchmod: {
        struct file *g = fd_get((int)a);
        if (!g) return -EBADF;
        if (!g->ip) return -EINVAL;
        if ((r = proprietaire(g->ip))) return r;
        g->ip->mode = (g->ip->mode & S_IFMT) | mode_permis(g->ip, b); g->ip->ctime = maintenant(); mmap_protege(g->ip);
        disque_inode(g->ip);
        return 0;
    }
    case SYS_chown: case SYS_lchown: {
        CHEMIN(p, a);
        if ((r = c->rax == SYS_chown ? namei(p, &ip) : lnamei(p, &ip))) return r;
        return change_proprietaire(ip, (u32)b, (u32)d);
    }
    case SYS_fchown:
        if (!(f = fd_get((int)a))) return -EBADF;
        if (!f->ip) return -EINVAL;
        return change_proprietaire(f->ip, (u32)b, (u32)d);
    case SYS_utime: {
        CHEMIN(p, a);
        struct utimbuf t = { maintenant(), maintenant() };
        if ((r = namei(p, &ip))) return r;
        if (b) { if (copyin(&t, b, sizeof t)) return -EFAULT; if ((r = proprietaire(ip))) return r; }
        else if (proprietaire(ip) && (r = permission(ip, W_OK))) return r;
        ip->atime = t.actime; ip->mtime = t.modtime; ip->ctime = maintenant();
        disque_inode(ip);
        return 0;
    }
    case SYS_umask: r = cur->umask; cur->umask = a & 0777; return r;
    case SYS_getdents: {
        if (!(f = fd_get((int)a))) return -EBADF;
        if (!f->ip || !S_ISDIR(f->ip->mode)) return -ENOTDIR;
        struct { u32 ino; char nom[NAME_MAX + 1]; } e;
        u64 n = 0;
        while (n + sizeof(struct dirent) <= d && f->off < f->ip->size) {
            inode_lit(f->ip, &e, f->off, sizeof e);
            if (e.ino) {
                struct dirent de; memset(&de, 0, sizeof de);
                de.d_ino = e.ino; strlcpy(de.d_name, e.nom, sizeof de.d_name);
                if (copyout(b + n, &de, sizeof de)) return -EFAULT;
                n += sizeof de;
            }
            f->off += sizeof e;
        }
        return (long)n;
    }
    case SYS_sync: disque_sync(); return 0;
    case SYS_statvfs: { CHEMIN(p, a); if ((r = namei(p, &ip))) return r; return systeme_etat(ip, b); }
    }
    return -ENOSYS;
}
