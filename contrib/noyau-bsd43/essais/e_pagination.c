#include "essai.h"
#include "pagination.h"
int main(void)
{
    static struct vm v;
    static unsigned char miroir[NESPACES][NPAGES * TPAGE];
    vm_init(&v, 8, 3);
    VERIFIE(vm_lit(&v, 0, 0) == 0 && v.fautes == 1);
    VERIFIE(vm_lit(&v, 0, 1) == 0 && v.fautes == 1);
    VERIFIE(vm_lit(&v, 0, NPAGES * TPAGE) == -1 && vm_ecrit(&v, NESPACES, 0, 1) == -1);
    int faux = 0; unsigned g = 1;
    for (int i = 0; i < 100000; i++) {           /* bien plus de pages que de cadres */
        g = g * 1103515245u + 12345u;
        int e = (g >> 8) % NESPACES; unsigned a = (g >> 10) % (NPAGES * TPAGE);
        if (g & 16) { miroir[e][a] = g >> 24; vm_ecrit(&v, e, a, g >> 24); }
        else faux += vm_lit(&v, e, a) != miroir[e][a];
    }
    VERIFIE(faux == 0 && v.ecritures > 0);
    vm_init(&v, 8, 3);                           /* une page tres utilisee reste en memoire */
    unsigned long f0 = 0;
    for (int i = 1; i < 60; i++) { vm_lit(&v, 0, 0); vm_lit(&v, 0, i * TPAGE); }
    f0 = v.fautes; vm_lit(&v, 0, 0);
    VERIFIE(v.fautes == f0);
    return bilan("pagination");
}
