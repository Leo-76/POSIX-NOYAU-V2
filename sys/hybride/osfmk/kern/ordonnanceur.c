#include <string.h>
#include "ordonnanceur.h"
static int priorite(const struct proc *p)
{
    int v = PUSER + p->cpu / 4 + 2 * p->nice;
    return v < PUSER ? PUSER : v > 127 ? 127 : v;
}
static void enfile(struct ordo *o, int i)
{
    int f = o->p[i].pri / 4;
    o->p[i].etat = P_PRET; o->p[i].suiv = -1;
    if (o->tete[f] < 0) o->tete[f] = i; else o->p[o->queue[f]].suiv = i;
    o->queue[f] = i;
}
static int defile(struct ordo *o)
{
    for (int f = 0; f < NFILES; f++) if (o->tete[f] >= 0) { int i = o->tete[f]; o->tete[f] = o->p[i].suiv; return i; }
    return -1;
}
static void commute(struct ordo *o)
{
    o->courant = defile(o); o->tranche = 0;
    if (o->courant >= 0) o->p[o->courant].etat = P_COURANT;
}
static void refile(struct ordo *o)      /* les priorites ont change : on reconstruit les files */
{
    for (int f = 0; f < NFILES; f++) o->tete[f] = -1;
    for (int i = 0; i < NPROC; i++) if (o->p[i].etat == P_PRET) enfile(o, i);
}
void ordo_init(struct ordo *o)
{
    memset(o, 0, sizeof *o); o->courant = -1;
    for (int f = 0; f < NFILES; f++) o->tete[f] = -1;
}
int ordo_cree(struct ordo *o, int nice)
{
    for (int i = 0; i < NPROC; i++) if (o->p[i].etat == P_LIBRE) {
        memset(&o->p[i], 0, sizeof o->p[i]);
        o->p[i].nice = nice; o->p[i].pri = priorite(&o->p[i]);
        enfile(o, i);
        if (o->courant < 0) commute(o);
        return i;
    }
    return -1;
}
/* une fois par seconde : charge moyenne, puis oubli progressif du temps consomme */
static void seconde(struct ordo *o)
{
    int n = 0;
    for (int i = 0; i < NPROC; i++) n += o->p[i].etat == P_PRET || o->p[i].etat == P_COURANT;
    o->charge = (o->charge * 236 + n * 256 * 20) / 256;     /* 0,92 ancien + 0,08 actuel */
    for (int i = 0; i < NPROC; i++) {
        struct proc *p = &o->p[i];
        if (p->etat == P_LIBRE) continue;
        if (p->etat == P_DORT) p->dormi++;
        p->cpu = (int)((long)p->cpu * 2 * o->charge / (2 * o->charge + 256)) + p->nice;
        if (p->cpu < 0) p->cpu = 0;
        if (p->cpu > 255) p->cpu = 255;
        p->pri = priorite(p);
    }
    refile(o);
}
void ordo_tic(struct ordo *o)
{
    o->horloge++;
    if (o->courant >= 0) {
        struct proc *p = &o->p[o->courant];
        p->tics++; o->tranche++;
        if (p->cpu < 255) p->cpu++;
        if (o->horloge % 4 == 0) p->pri = priorite(p);
    }
    if (o->horloge % 100 == 0) seconde(o);
    if (o->courant < 0) { commute(o); return; }
    int f = o->p[o->courant].pri / 4, meilleure = 0;
    while (meilleure < NFILES && o->tete[meilleure] < 0) meilleure++;
    if (meilleure < f || (o->tranche >= QUANTUM && meilleure == f)) { enfile(o, o->courant); commute(o); }
}
void ordo_dort(struct ordo *o, const void *canal)
{
    if (o->courant < 0) return;
    o->p[o->courant].etat = P_DORT; o->p[o->courant].canal = canal; o->p[o->courant].dormi = 0;
    commute(o);
}
void ordo_reveille(struct ordo *o, const void *canal)
{
    for (int i = 0; i < NPROC; i++) {
        struct proc *p = &o->p[i];
        if (p->etat != P_DORT || p->canal != canal) continue;
        for (int s = 0; s < p->dormi && p->cpu; s++) p->cpu = (int)((long)p->cpu * 2 * o->charge / (2 * o->charge + 256));
        p->pri = priorite(p);
        enfile(o, i);
    }
    if (o->courant < 0) commute(o);
}
/* NOYAU-ESSAI : ajout, retirer un processus qui se termine (pret, courant ou endormi) */
void ordo_retire(struct ordo *o, int i)
{
    if (o->p[i].etat == P_PRET) {
        int f = o->p[i].pri / 4, avant = -1, k = o->tete[f];
        while (k >= 0 && k != i) { avant = k; k = o->p[k].suiv; }
        if (k == i) {
            if (avant < 0) o->tete[f] = o->p[i].suiv; else o->p[avant].suiv = o->p[i].suiv;
            if (o->queue[f] == i) o->queue[f] = avant;
        }
    }
    o->p[i].etat = P_LIBRE;
    if (o->courant == i) commute(o);
}
