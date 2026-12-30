/* Cache de tampons : hachage, liste du moins recemment utilise, ecriture differee */
#ifndef CACHE_H
#define CACHE_H
#define TBLOC 1024
#define NTAMPONS 32
#define NHACHE 16
struct tampon {
    int bloc; char valide, sale; int pris;
    struct tampon *hsuiv, *lprec, *lsuiv;
    unsigned char d[TBLOC];
};
struct cache {
    unsigned char *disque; int nblocs;
    struct tampon t[NTAMPONS], *hache[NHACHE], libre;
    unsigned long lectures, ecritures;
};
/* NOYAU-BSD : le disque est atteint par ces deux fonctions (fournies par sys/kern/fs.c) */
void disque_lit_bloc(int bloc, void *d);
void disque_ecrit_bloc(int bloc, const void *s);
void cache_init(struct cache *c, unsigned char *disque, int nblocs);
struct tampon *cache_lit(struct cache *c, int bloc);     /* NULL : bloc invalide ou plus de tampon */
void cache_rend(struct cache *c, struct tampon *t, int modifie);
void cache_sync(struct cache *c);
#endif
