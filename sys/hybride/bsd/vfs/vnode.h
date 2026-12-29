/* Descripteurs au-dessus d'une interface vnode (BSD43-Mecanismes src/vnode.h), adapte pour le noyau :
 * operations supplementaires (recherche, creation, fermeture...), table des fichiers ouverts commune
 * a tous les processus (fork partage la position), lecture qui peut demander d'attendre (-2). */
#ifndef VNODE_H
#define VNODE_H
#include <stddef.h>
struct vnode;
struct fichier;
#define VNOM 28
struct vops {
    long (*lit)(struct vnode *, long pos, void *, size_t);       /* -2 : rien pour l'instant */
    long (*ecrit)(struct vnode *, long pos, const void *, size_t);
    struct vnode *(*cherche)(struct vnode *rep, const char *nom);
    struct vnode *(*cree)(struct vnode *rep, const char *nom, int est_rep);
    int (*supprime)(struct vnode *rep, const char *nom);
    int (*entree)(struct vnode *rep, int rang, char *nom, int *est_rep, long *taille);
    void (*ferme)(struct fichier *);                              /* derniere reference */
    const void *attente;                        /* canal de sommeil commun, si le vnode n'a pas de prive */
    int (*pret)(struct fichier *);              /* 1 : lisible, 4 : ecrivable, 16 : rompu ; 0 : non attendable */
};
struct vnode { const struct vops *ops; void *prive; long taille; char nom[VNOM]; struct vnode *fils, *frere, *monte; int rep, ino, ouvert; };
enum { F_LECTURE = 1, F_ECRITURE = 2, F_NONBLOQ = 4 };
extern void (*fd_oubli)(struct fichier *);              /* appelee a la derniere fermeture */
struct fichier { struct vnode *v; long pos; int refs, mode; };
#define NDESC 16
#define NFICHIERS 64
struct fdt { struct fichier *d[NDESC]; };
struct vnode *v_racine(void);                                    /* racine d'un systeme en memoire */
struct vnode *v_cree(struct vnode *rep, const char *nom, int est_rep);
struct vnode *v_nul(struct vnode *rep, const char *nom);         /* peripherique : avale tout */
int  v_en_memoire(const struct vnode *v);
int  v_monte(struct vnode *sur, struct vnode *racine);
struct vnode *v_resout(struct vnode *racine, const char *chemin);
int  fd_ouvre(struct fdt *f, struct vnode *v, int mode);
int  fd_ferme(struct fdt *f, int d);
void fd_ferme_tout(struct fdt *f);
void fd_copie(const struct fdt *pere, struct fdt *fils);
int  fd_dup2(struct fdt *f, int ancien, int nouveau);
struct fichier *fd_de(struct fdt *f, int d);
long fd_lit(struct fdt *f, int d, void *p, size_t n);
long fd_ecrit(struct fdt *f, int d, const void *p, size_t n);
#endif
