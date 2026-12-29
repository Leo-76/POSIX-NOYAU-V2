/* Table de routage : le prefixe le plus long l'emporte */
#ifndef ROUTE_H
#define ROUTE_H
#include <stdint.h>
struct nrt { struct nrt *fils[2]; int passerelle; };      /* -1 : pas de route ici */
struct nrt *rt_cree(void);
int rt_ajoute(struct nrt *r, uint32_t adr, int masque, int passerelle);
int rt_retire(struct nrt *r, uint32_t adr, int masque);
int rt_cherche(const struct nrt *r, uint32_t adr);        /* passerelle, ou -1 */
void rt_detruit(struct nrt *r);
#endif
