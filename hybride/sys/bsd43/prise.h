/* Sockets du domaine local : flux et datagrammes, noms, file d'attente, passage de droits */
#ifndef PRISE_H
#define PRISE_H
#include <stddef.h>
enum { PR_FLUX = 1, PR_DGRAM };
#define PNB 16
#define PTAMPON 512
#define PNMSG 8
struct message { int lg, droit; unsigned char d[PTAMPON]; };
struct prise { int type, ecoute, pair, attente[4], nattente, max; char nom[32]; struct message m[PNMSG]; int tete, n; };
struct domaine { struct prise s[PNB]; };
void so_init(struct domaine *d);
int so_cree(struct domaine *d, int type);
int so_lie(struct domaine *d, int s, const char *nom);
int so_ecoute(struct domaine *d, int s, int max);
int so_connecte(struct domaine *d, int s, const char *nom);
int so_accepte(struct domaine *d, int s);
long so_envoie(struct domaine *d, int s, const void *p, size_t n, int droit);   /* droit : -1 si aucun */
long so_envoie_a(struct domaine *d, int s, const void *p, size_t n, const char *nom);
long so_recoit(struct domaine *d, int s, void *p, size_t n, int *droit);        /* -2 : rien ; 0 : fin */
void so_ferme(struct domaine *d, int s);
#endif
