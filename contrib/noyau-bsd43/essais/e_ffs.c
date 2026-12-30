#include "essai.h"
#include "ffs.h"
static unsigned char disque[NGROUPES * BGROUPE * TBLOC], a[300000], b[300000];
int main(void)
{
    static struct cache c; struct ffs f;
    cache_init(&c, disque, NGROUPES * BGROUPE);
    VERIFIE(ffs_formate(&f, &c) == 0);
    for (int i = 0; i < (int)sizeof a; i++) a[i] = i * 7 + i / 1000;
    int d1 = ffs_cree(&f, RACINE, "un", F_REPERTOIRE), d2 = ffs_cree(&f, RACINE, "deux", F_REPERTOIRE);
    VERIFIE(d1 > 0 && d2 > 0 && GROUPE_DE(d1) != GROUPE_DE(d2));      /* repertoires disperses */
    int x = ffs_cree(&f, d1, "petit", F_FICHIER);
    VERIFIE(x > 0 && GROUPE_DE(x) == GROUPE_DE(d1));                  /* fichier pres de son repertoire */
    VERIFIE(ffs_cree(&f, d1, "petit", F_FICHIER) == -1);
    VERIFIE(ffs_ecrit(&f, x, a, 100) == 100);
    struct inode i; ffs_inode(&f, x, &i);
    int y = ffs_cree(&f, d1, "autre", F_FICHIER); ffs_ecrit(&f, y, a, 100);
    struct inode j; ffs_inode(&f, y, &j);
    VERIFIE(i.direct[0] / FRAGS == j.direct[0] / FRAGS);              /* deux restes dans un bloc */
    int gros = ffs_cree(&f, d2, "gros", F_FICHIER);
    VERIFIE(ffs_ecrit(&f, gros, a, sizeof a) == (int)sizeof a);       /* avec bloc indirect */
    VERIFIE(ffs_lit(&f, gros, b, sizeof b) == (int)sizeof a && !memcmp(a, b, sizeof a));
    ffs_inode(&f, gros, &i);
    VERIFIE(i.indirect && i.direct[0] / BGROUPE == GROUPE_DE(gros));
    cache_sync(&c);
    static struct cache c2; struct ffs f2 = { &c2 };                  /* relu depuis le disque */
    cache_init(&c2, disque, NGROUPES * BGROUPE);
    int u = ffs_cherche(&f2, RACINE, "un");
    VERIFIE(u == d1 && ffs_lit(&f2, ffs_cherche(&f2, u, "petit"), b, sizeof b) == 100 && !memcmp(a, b, 100));
    int avant = 0, apres = 0;
    for (int g = 0; g < NGROUPES; g++) avant += ffs_frags_libres(&f2, g);
    int z = ffs_cree(&f2, u, "z", F_FICHIER); ffs_ecrit(&f2, z, a, 50000);
    VERIFIE(ffs_supprime(&f2, u, "z") == 0 && ffs_cherche(&f2, u, "z") == -1);
    for (int g = 0; g < NGROUPES; g++) apres += ffs_frags_libres(&f2, g);
    VERIFIE(apres >= avant - 1);                                      /* le repertoire peut avoir grandi */
    VERIFIE(ffs_supprime(&f2, RACINE, "un") == -1);                   /* non vide */
    return bilan("ffs");
}
