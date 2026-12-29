/* charge moyenne et facteur Mach, a la maniere de GNU Mach : toutes les cinq
   secondes, on compte les fils prets et on lisse sur 1, 5 et 15 minutes */
#include "k.h"
#include "mach/mach_host.h"

#define PERIODE (5 * HZ)
#define UN 65536UL              /* virgule fixe */

/* exp(-5/60), exp(-5/300) et exp(-5/900), en 65536emes */
static const u64 garde[3] = { 60296, 64453, 65173 };
static u64 charge[3];                                   /* fils prets */
static u64 facteur[3] = { UN, UN, UN };                 /* part du processeur disponible a un fil de plus */

/* appele par l'horloge a chaque tic, avant les reveils du tic */
void compute_mach_factor(void)
{
    if (tics % PERIODE) return;
    u64 prets = 0;
    for (int i = 0; i < NFIL; i++)
        if (fils[i].etat == F_PRET && fils[i].p->etat == VIVANT) prets++;
    for (int k = 0; k < 3; k++) {
        charge[k] = (charge[k] * garde[k] + prets * UN * (UN - garde[k])) / UN;
        facteur[k] = (facteur[k] * garde[k] + UN / (prets + 1) * (UN - garde[k])) / UN;
    }
}

/* les moyennes, en milliemes (LOAD_SCALE) */
void charge_lit(struct host_load_info *h)
{
    for (int k = 0; k < 3; k++) {
        h->avenrun[k] = (charge[k] * LOAD_SCALE + UN / 2) / UN;
        h->mach_factor[k] = (facteur[k] * LOAD_SCALE + UN / 2) / UN;
    }
}
