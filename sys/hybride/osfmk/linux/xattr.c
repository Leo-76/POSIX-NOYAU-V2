/* attributs etendus « user. » : une table du noyau, pour les fichiers et dossiers en memoire seulement
   (le format ffs du disque n'a pas de place pour eux).
   Arguments : cible (chemin, ou descripteur si le drapeau XATTR_FD), nom, valeur, taille, r8 = drapeaux ;
   listxattr : cible, tampon, taille, drapeaux dans r10 ; removexattr : cible, nom, drapeaux dans rdx. */
#include "linux.h"

#define NXATTR 32
#define XATTR_FD 0x100
static struct attr { const struct vnode *v; unsigned taille; char nom[XATTR_NAME_MAX + 1]; uint8_t val[XATTR_SIZE_MAX]; } attrs[NXATTR];

void xattr_oublie(const struct vnode *v)
{
    for (int i = 0; i < NXATTR; i++) if (attrs[i].v == v) attrs[i].v = NULL;
}

static struct attr *cherche(const struct vnode *v, const char *nom)
{
    for (int i = 0; i < NXATTR; i++) if (attrs[i].v == v && !strcmp(attrs[i].nom, nom)) return &attrs[i];
    return NULL;
}

static long cible(uint64_t c, int drapeaux, struct vnode **v)
{
    if (drapeaux & XATTR_FD) {
        struct fichier *f = fd_de(&courant->fd, (int)c);
        if (!f) return -EBADF;
        *v = f->v;
        return 0;
    }
    char t[96], p[96];
    if (chaine_de(t, c, sizeof t) <= 0) return -EFAULT;
    *v = fs_chemin(courant->cwd, t, p, sizeof p) ? NULL : fs_vnode(p);
    return *v ? 0 : -ENOENT;
}

static long nom_lit(char *nom, uint64_t u)
{
    if (chaine_de(nom, u, XATTR_NAME_MAX + 1) < 0) return -ERANGE;
    if (strncmp(nom, "user.", 5)) return -ENOTSUP;
    return nom[5] ? 0 : -EINVAL;
}

long xattr_appel(struct cadre_trap *c)
{
    int liste = c->rax == SYS_listxattr, retire = c->rax == SYS_removexattr, pose = c->rax == SYS_setxattr;
    int drapeaux = (int)(liste ? c->r10 : retire ? c->rdx : c->r8);
    struct vnode *v;
    char nom[XATTR_NAME_MAX + 1];
    long r = cible(c->rdi, drapeaux, &v);
    if (r) return r;
    if (!liste && (r = nom_lit(nom, c->rsi))) return r;
    if (!v_en_memoire(v)) return -ENOTSUP;
    if (liste) {
        uint64_t total = 0;
        for (int i = 0; i < NXATTR; i++) if (attrs[i].v == v) {
            uint64_t n = strlen(attrs[i].nom) + 1;
            if (c->rdx) {
                if (total + n > c->rdx) return -ERANGE;
                if (copie_vers(c->rsi + total, attrs[i].nom, n)) return -EFAULT;
            }
            total += n;
        }
        return (long)total;
    }
    struct attr *a = cherche(v, nom);
    if (pose) {
        uint64_t n = c->r10;
        if (drapeaux & ~(XATTR_FD | XATTR_CREATE | XATTR_REPLACE)) return -EINVAL;
        if (n > XATTR_SIZE_MAX) return -ERANGE;
        if (a && (drapeaux & XATTR_CREATE)) return -EEXIST;
        if (!a && (drapeaux & XATTR_REPLACE)) return -ENODATA;
        uint8_t val[XATTR_SIZE_MAX];
        if (copie_de(val, c->rdx, n)) return -EFAULT;
        for (int i = 0; !a && i < NXATTR; i++) if (!attrs[i].v) a = &attrs[i];
        if (!a) return -ENOSPC;
        a->v = v; a->taille = (unsigned)n;
        strlcpy(a->nom, nom, sizeof a->nom);
        memcpy(a->val, val, n);
        return 0;
    }
    if (!a) return -ENODATA;
    if (retire) { a->v = NULL; return 0; }
    if (c->r10) {
        if (c->r10 < a->taille) return -ERANGE;
        if (copie_vers(c->rdx, a->val, a->taille)) return -EFAULT;
    }
    return a->taille;
}
