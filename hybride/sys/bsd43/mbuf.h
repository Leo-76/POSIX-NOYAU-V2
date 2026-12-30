/* Chaines de mbufs et tube bati dessus */
#ifndef MBUF_H
#define MBUF_H
#include <stddef.h>
#define MLEN 112
struct mbuf { struct mbuf *suiv; int debut, lg; unsigned char d[MLEN]; };
struct tube { struct mbuf *tete, *queue; size_t n, haut; int ferme; };
void tube_init(struct tube *t, size_t haut);
long tube_ecrit(struct tube *t, const void *s, size_t n);    /* octets acceptes ; -1 : ferme ou memoire */
long tube_lit(struct tube *t, void *d, size_t n);            /* -2 : rien pour l'instant ; 0 : fin */
void tube_vide(struct tube *t);
extern long mbufs_pris;
#endif
