/* attributs etendus « user. » : une table du noyau, pour les fichiers et
   dossiers en memoire seulement (le format de /disque n'a pas de place pour eux) */
#include "linux.h"

#define NXATTR 128
static struct attr { u32 ino; u16 taille; char nom[XATTR_NAME_MAX + 1]; u8 val[XATTR_SIZE_MAX]; } attrs[NXATTR];

void xattr_oublie(u32 ino)
{
    for (int i = 0; i < NXATTR; i++) if (attrs[i].ino == ino) attrs[i].ino = 0;
}

static struct attr *cherche(u32 ino, const char *nom)
{
    for (int i = 0; i < NXATTR; i++) if (attrs[i].ino == ino && !strcmp(attrs[i].nom, nom)) return &attrs[i];
    return NULL;
}

static long cible(u64 c, int genre, struct inode **ip)
{
    if (genre == XATTR_PAR_FD) {
        struct file *f = fd_get((int)c);
        if (!f) return -EBADF;
        if (!(*ip = f->ip)) return -ENOTSUP;
        return 0;
    }
    char p[PATH_MAX];
    long r = copyinstr(p, c, sizeof p);
    if (r < 0) return r;
    return genre == XATTR_PAR_LIEN ? lnamei(p, ip) : namei(p, ip);
}

static long nom_lit(char *nom, u64 u)
{
    long r = copyinstr(nom, u, XATTR_NAME_MAX + 1);
    if (r < 0) return r == -ENAMETOOLONG ? -ERANGE : r;
    if (memcmp(nom, "user.", 5)) return -ENOTSUP;
    return nom[5] ? 0 : -EINVAL;
}

/* arguments : cible, nom, valeur, taille, r8 = genre | drapeaux << 8 ;
   listxattr : cible, tampon, taille, genre ; removexattr : cible, nom, genre */
long xattr_appel(struct cadre *c)
{
    int liste = c->rax == SYS_listxattr, retire = c->rax == SYS_removexattr, pose = c->rax == SYS_setxattr;
    int genre = (int)(liste ? c->r10 : retire ? c->rdx : c->r8) & 0xff;
    int drapeaux = pose ? (int)(c->r8 >> 8) : 0;
    struct inode *ip;
    char nom[XATTR_NAME_MAX + 1];
    long r = cible(c->rdi, genre, &ip);
    if (r) return r;
    if (!liste && (r = nom_lit(nom, c->rsi))) return r;
    if (ip->disque) return -ENOTSUP;
    if (!S_ISREG(ip->mode) && !S_ISDIR(ip->mode)) return pose || retire ? -EPERM : liste ? 0 : -ENODATA;
    if ((r = permission(ip, pose || retire ? W_OK : R_OK))) return r;
    if (liste) {
        u64 total = 0;
        for (int i = 0; i < NXATTR; i++) if (attrs[i].ino == ip->ino) {
            u64 n = strlen(attrs[i].nom) + 1;
            if (c->rdx) {
                if (total + n > c->rdx) return -ERANGE;
                if (copyout(c->rsi + total, attrs[i].nom, n)) return -EFAULT;
            }
            total += n;
        }
        return (long)total;
    }
    struct attr *a = cherche(ip->ino, nom);
    if (pose) {
        u64 n = c->r10;
        if (drapeaux & ~(XATTR_CREATE | XATTR_REPLACE)) return -EINVAL;
        if (n > XATTR_SIZE_MAX) return -E2BIG;
        if (a && (drapeaux & XATTR_CREATE)) return -EEXIST;
        if (!a && (drapeaux & XATTR_REPLACE)) return -ENODATA;
        u8 v[XATTR_SIZE_MAX];
        if (n && copyin(v, c->rdx, n)) return -EFAULT;
        for (int i = 0; !a && i < NXATTR; i++) if (!attrs[i].ino) a = &attrs[i];
        if (!a) return -ENOSPC;
        a->ino = ip->ino; a->taille = (u16)n;
        strlcpy(a->nom, nom, sizeof a->nom);
        memcpy(a->val, v, n);
    } else {
        if (!a) return -ENODATA;
        if (retire) a->ino = 0;
        else {
            if (c->r10) {
                if (c->r10 < a->taille) return -ERANGE;
                if (copyout(c->rdx, a->val, a->taille)) return -EFAULT;
            }
            return a->taille;
        }
    }
    ip->ctime = maintenant();
    return 0;
}
