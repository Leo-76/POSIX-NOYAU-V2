#ifndef FS_H
#define FS_H
#include "noyau.h"
#include "../import/bsd43/vnode.h"
#include <abi.h>
void fs_init(void);
void fs_sync(void);
void fs_stats(unsigned long *lus, unsigned long *ecrits);
/* chemins : normalise cwd + chemin ("." et ".." sont resolus sur le texte) */
int fs_chemin(const char *cwd, const char *chemin, char *d, size_t max);
int fs_ouvre(struct fdt *f, const char *chemin, int options);
int fs_mkdir(const char *chemin);
int fs_supprime(const char *chemin);
int fs_stat(const char *chemin, struct entree_sys *e);
struct vnode *fs_vnode(const char *chemin);
/* lit un fichier entier dans un tampon du tas (a liberer) */
uint8_t *fs_charge(const char *chemin, size_t *taille);
/* tube.c et prise_k.c */
int tube_ouvre(struct fdt *f, int d[2]);
void prise_init(void);
int prise_cree(struct fdt *f, int type);
int prise_lie(struct fdt *f, int d, const char *nom);
int prise_ecoute(struct fdt *f, int d, int max);
int prise_connecte(struct fdt *f, int d, const char *nom);
long prise_accepte(struct fdt *f, int d);
/* net.c */
void net_init(void);
void net_interruption(void);
void net_horloge(void);
int  net_irq(void);                          /* -1 : pas de carte */
int  net_ping(uint32_t ip, int seq);
long net_ping_reponse(void);                 /* -2 : pas encore */
int  net_tcp(struct fdt *f, uint32_t ip, int port);
int  net_tcp_etat(struct fdt *f, int d);     /* 1 : connecte, -2 : en cours, -1 : echec */
#endif
