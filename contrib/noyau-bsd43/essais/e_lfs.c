#include "essai.h"
#include "lfs.h"
int main(void)
{
    static struct lfs l; lfs_init(&l);
    unsigned char b[LBLOC], v[LNFIC] = { 0 };
    VERIFIE(lfs_lit(&l, 0, b) == -1);
    unsigned g = 7; int rates = 0;
    for (int i = 0; i < 20000; i++) {
        g = g * 1103515245u + 12345u;
        int f = (g >> 16) % LNFIC; v[f] = g >> 24; memset(b, v[f], LBLOC);
        rates += lfs_ecrit(&l, f, b) != 0;
    }
    int faux = 0;
    for (int f = 0; f < LNFIC; f++) faux += lfs_lit(&l, f, b) || b[0] != v[f] || b[LBLOC - 1] != v[f];
    VERIFIE(rates == 0 && faux == 0);                 /* bien plus d'ecritures que de blocs */
    return bilan("lfs");
}
