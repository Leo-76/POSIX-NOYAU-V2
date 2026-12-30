/* Systeme de fichiers a journal (idee de LFS) : on n'ecrit jamais sur place, un nettoyeur recupere */
#ifndef LFS_H
#define LFS_H
#define LBLOC 64
#define LSEG 8                 /* blocs par segment */
#define LNSEG 16
#define LNFIC 16
struct lfs {
    unsigned char d[LNSEG][LSEG][LBLOC];
    int carte[LNFIC];                        /* fichier -> adresse de sa derniere version, ou -1 */
    int proprio[LNSEG * LSEG];               /* adresse -> fichier qui l'a ecrit */
    int tete, seg;                           /* prochaine position */
    unsigned long nettoyes;
};
void lfs_init(struct lfs *l);
int  lfs_ecrit(struct lfs *l, int fic, const void *bloc);    /* un fichier = un bloc */
int  lfs_lit(struct lfs *l, int fic, void *bloc);
#endif
