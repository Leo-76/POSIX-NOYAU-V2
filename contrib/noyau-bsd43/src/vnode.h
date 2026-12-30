/* Descripteurs au-dessus d'une interface vnode : plusieurs sortes de fichiers, montage, E/S eclatees */
#ifndef VNODE_H
#define VNODE_H
#include <stddef.h>
struct vnode;
struct vops {
    long (*lit)(struct vnode *, long pos, void *, size_t);
    long (*ecrit)(struct vnode *, long pos, const void *, size_t);
};
struct vnode { const struct vops *ops; void *prive; long taille; char nom[28]; struct vnode *fils, *frere, *monte; int rep; };
struct fichier { struct vnode *v; long pos; int refs; };
#define NDESC 16
struct fdt { struct fichier *d[NDESC]; struct fichier table[NDESC]; };
struct morceau { void *base; size_t lg; };
struct vnode *v_racine(void);                                    /* systeme de fichiers en memoire */
struct vnode *v_cree(struct vnode *rep, const char *nom, int est_rep);
struct vnode *v_nul(struct vnode *rep, const char *nom);         /* peripherique : avale tout */
struct vnode *v_resout(struct vnode *racine, const char *chemin);
int  v_monte(struct vnode *sur, struct vnode *racine);
void v_detruit(struct vnode *v);
int  fd_ouvre(struct fdt *f, struct vnode *v);
int  fd_ferme(struct fdt *f, int d);
int  fd_dup2(struct fdt *f, int ancien, int nouveau);
long fd_cherche(struct fdt *f, int d, long pos);
long fd_lit(struct fdt *f, int d, void *p, size_t n);
long fd_ecrit(struct fdt *f, int d, const void *p, size_t n);
long fd_readv(struct fdt *f, int d, const struct morceau *m, int n);
long fd_writev(struct fdt *f, int d, const struct morceau *m, int n);
#endif
