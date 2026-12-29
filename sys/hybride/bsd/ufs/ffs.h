/* Systeme de fichiers a groupes de cylindres et fragments, dans l'esprit du FFS (format a nous) */
#ifndef FFS_H
#define FFS_H
#include "cache.h"
#define NGROUPES 8
#define BGROUPE 512               /* fragments (blocs du cache) par groupe */
#define NINODES 64                /* par groupe */
#define FRAGS 8                   /* fragments par bloc */
#define NDIRECT 12
#define NINDIRECT (TBLOC / 4)
#define MAXBPG 16                 /* blocs d'un gros fichier par groupe */
#define NOM 28
struct inode { int type, taille; int direct[NDIRECT]; int indirect; };
enum { F_LIBRE, F_FICHIER, F_REPERTOIRE };
struct ffs { struct cache *c; };
int ffs_formate(struct ffs *f, struct cache *c);
int ffs_cree(struct ffs *f, int rep, const char *nom, int type);      /* inode, ou -1 */
int ffs_cherche(struct ffs *f, int rep, const char *nom);
int ffs_ecrit(struct ffs *f, int ino, const void *src, int n);        /* remplace le contenu */
int ffs_lit(struct ffs *f, int ino, void *dst, int max);
int ffs_entree(struct ffs *f, int rep, int rang, char *nom);
int ffs_lit_a(struct ffs *f, int ino, int dec, void *dst, int n);   /* NOYAU-ESSAI : lecture a une position */
int ffs_monte(struct ffs *f, struct cache *c);        /* NOYAU-ESSAI : 0 si le disque porte deja ce format */
int ffs_supprime(struct ffs *f, int rep, const char *nom);
int ffs_inode(struct ffs *f, int ino, struct inode *i);
int ffs_frags_libres(struct ffs *f, int groupe);
#define RACINE 0
#define GROUPE_DE(ino) ((ino) / NINODES)
#endif
