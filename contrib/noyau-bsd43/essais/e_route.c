#include "essai.h"
#include "route.h"
#define IP(a,b,c,d) ((uint32_t)(a) << 24 | (b) << 16 | (c) << 8 | (d))
int main(void)
{
    struct nrt *r = rt_cree();
    VERIFIE(rt_cherche(r, IP(10,0,0,1)) == -1);
    rt_ajoute(r, 0, 0, 1); rt_ajoute(r, IP(10,0,0,0), 8, 2); rt_ajoute(r, IP(10,1,0,0), 16, 3); rt_ajoute(r, IP(10,1,2,3), 32, 4);
    VERIFIE(rt_cherche(r, IP(8,8,8,8)) == 1 && rt_cherche(r, IP(10,9,0,1)) == 2);
    VERIFIE(rt_cherche(r, IP(10,1,9,9)) == 3 && rt_cherche(r, IP(10,1,2,3)) == 4);
    VERIFIE(!rt_retire(r, IP(10,1,0,0), 16) && rt_cherche(r, IP(10,1,9,9)) == 2 && rt_retire(r, IP(10,1,0,0), 16) == -1);
    rt_detruit(r);
    return bilan("route");
}
