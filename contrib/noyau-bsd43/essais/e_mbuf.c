#include "essai.h"
#include "mbuf.h"
int main(void)
{
    struct tube t; static unsigned char a[5000], b[5000];
    for (int i = 0; i < 5000; i++) a[i] = i % 251;
    tube_init(&t, 4096);
    VERIFIE(tube_lit(&t, b, 10) == -2);
    VERIFIE(tube_ecrit(&t, a, 5000) == 4096 && tube_ecrit(&t, a, 1) == 0);
    VERIFIE(tube_lit(&t, b, 1000) == 1000 && tube_ecrit(&t, a + 4096, 904) == 904);
    long n = 1000, k;
    while ((k = tube_lit(&t, b + n, 333)) > 0) n += k;
    VERIFIE(n == 5000 && !memcmp(a, b, 5000) && mbufs_pris == 0);
    tube_ecrit(&t, a, 300); t.ferme = 1;
    VERIFIE(tube_ecrit(&t, a, 1) == -1 && tube_lit(&t, b, 5000) == 300 && tube_lit(&t, b, 1) == 0);
    tube_vide(&t);
    return bilan("mbuf");
}
