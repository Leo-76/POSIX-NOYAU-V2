#include "essai.h"
#include "ordonnanceur.h"
int main(void)
{
    static struct ordo o;
    ordo_init(&o);
    int a = ordo_cree(&o, 0), b = ordo_cree(&o, 0);
    for (int i = 0; i < 6000; i++) ordo_tic(&o);
    long d = (long)o.p[a].tics - (long)o.p[b].tics;
    VERIFIE(d > -300 && d < 300);                 /* deux egaux se partagent le processeur */
    ordo_init(&o);
    a = ordo_cree(&o, 0); b = ordo_cree(&o, 15);
    for (int i = 0; i < 6000; i++) ordo_tic(&o);
    VERIFIE(o.p[a].tics > 2 * o.p[b].tics && o.p[b].tics > 0);   /* nice ralentit sans affamer */
    ordo_init(&o);
    a = ordo_cree(&o, 0); b = ordo_cree(&o, 0);
    int canal;
    VERIFIE(o.courant == a);
    ordo_dort(&o, &canal);
    VERIFIE(o.courant == b);
    for (int i = 0; i < 500; i++) ordo_tic(&o);
    ordo_reveille(&o, &canal);
    ordo_tic(&o);
    VERIFIE(o.courant == a);                      /* l'interactif repasse devant le calculateur */
    return bilan("ordonnanceur");
}
