/* Ce que le noyau offre aux appels Linux et XNU, et les avis qu'il leur envoie. */
#ifndef KERN_COMPAT_H
#define KERN_COMPAT_H
#include "proc.h"
#include <compat.h>

/* memoire du programme courant : 0, ou -1 si l'adresse est refusee */
int copie_de(void *d, uint64_t u, size_t n);
int copie_vers(uint64_t u, const void *s, size_t n);
int chaine_de(char *d, uint64_t u, size_t max);             /* longueur, ou -1 */
/* dort sur le canal jusqu'a un reveil ou jusqu'au tic fin (0 : sans echeance) */
void dort_jusqua(const void *canal, uint64_t fin);
void patiente(void);                                         /* dort jusqu'au tic suivant */

void compat_init(void);
long compat_appel(struct cadre_trap *c);
void compat_horloge(void);
void compat_mort(int pid);
void compat_cree(const char *chemin);
void compat_modifie(struct vnode *v);
void compat_supprime(const char *chemin, struct vnode *v);   /* v : repere, deja detruit */
#endif
