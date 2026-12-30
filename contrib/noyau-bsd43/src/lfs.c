#include <string.h>
#include "lfs.h"
void lfs_init(struct lfs *l)
{
    memset(l, 0, sizeof *l);
    for (int i = 0; i < LNFIC; i++) l->carte[i] = -1;
    for (int i = 0; i < LNSEG * LSEG; i++) l->proprio[i] = -1;
}
static int vivant(struct lfs *l, int a) { int f = l->proprio[a]; return f >= 0 && l->carte[f] == a; }
static int libre(struct lfs *l, int s) { for (int i = 0; i < LSEG; i++) if (vivant(l, s * LSEG + i)) return 0; return 1; }
static void ajoute(struct lfs *l, int fic, const void *bloc)
{
    int a = l->seg * LSEG + l->tete++;
    memcpy(l->d[a / LSEG][a % LSEG], bloc, LBLOC);
    l->proprio[a] = fic; l->carte[fic] = a;
}
static int segment_libre(struct lfs *l)
{
    for (int k = 1; k < LNSEG; k++) { int s = (l->seg + k) % LNSEG; if (libre(l, s)) return s; }
    return -1;
}
/* vide le segment le moins rempli en recopiant ses blocs vivants en tete du journal */
static void nettoie(struct lfs *l)
{
    int choix = -1, moins = LSEG;
    for (int s = 0; s < LNSEG; s++) {
        int n = 0; for (int i = 0; i < LSEG; i++) n += vivant(l, s * LSEG + i);
        if (s != l->seg && n && n < moins && n <= LSEG - l->tete) choix = s, moins = n;
    }
    if (choix < 0) return;
    for (int i = 0; i < LSEG; i++) {
        int a = choix * LSEG + i;
        if (vivant(l, a)) ajoute(l, l->proprio[a], l->d[choix][i]);
    }
    l->nettoyes++;
}
int lfs_ecrit(struct lfs *l, int fic, const void *bloc)
{
    if (fic < 0 || fic >= LNFIC) return -1;
    if (l->tete == LSEG) {
        int s = segment_libre(l);
        if (s < 0) return -1;
        l->seg = s; l->tete = 0;
        int libres = 0; for (int i = 0; i < LNSEG; i++) libres += i != s && libre(l, i);
        if (libres < 2) nettoie(l);
        if (l->tete == LSEG) return lfs_ecrit(l, fic, bloc);
    }
    ajoute(l, fic, bloc);
    return 0;
}
int lfs_lit(struct lfs *l, int fic, void *bloc)
{
    if (fic < 0 || fic >= LNFIC || l->carte[fic] < 0) return -1;
    memcpy(bloc, l->d[l->carte[fic] / LSEG][l->carte[fic] % LSEG], LBLOC);
    return 0;
}
