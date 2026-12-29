/* Files de priorite a retroaction, dans l'esprit de 4.3BSD */
#ifndef ORDONNANCEUR_H
#define ORDONNANCEUR_H
#define NPROC 64
#define NFILES 32
#define PUSER 50
#define QUANTUM 10            /* en tics de 10 ms */
enum { P_LIBRE, P_PRET, P_COURANT, P_DORT };
struct proc { int etat, nice, pri, cpu, dormi; unsigned long tics; const void *canal; int suiv; };
struct ordo { struct proc p[NPROC]; int tete[NFILES], queue[NFILES]; int courant, tranche; unsigned long horloge; int charge; /* x256 */ };
void ordo_init(struct ordo *o);
int  ordo_cree(struct ordo *o, int nice);
void ordo_tic(struct ordo *o);                        /* interruption d'horloge */
void ordo_dort(struct ordo *o, const void *canal);    /* le processus courant s'endort */
void ordo_reveille(struct ordo *o, const void *canal);
void ordo_retire(struct ordo *o, int i);              /* NOYAU-ESSAI : fin d'un processus */
#endif
