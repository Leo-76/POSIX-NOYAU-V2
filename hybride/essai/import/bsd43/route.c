#include <stdlib.h>
#include "route.h"
struct nrt *rt_cree(void) { struct nrt *n = calloc(1, sizeof *n); if (n) n->passerelle = -1; return n; }
int rt_ajoute(struct nrt *r, uint32_t a, int m, int p)
{
    if (m < 0 || m > 32 || p < 0) return -1;
    for (int i = 0; i < m; i++) {
        int b = a >> (31 - i) & 1;
        if (!r->fils[b] && !(r->fils[b] = rt_cree())) return -1;
        r = r->fils[b];
    }
    r->passerelle = p;
    return 0;
}
int rt_retire(struct nrt *r, uint32_t a, int m)
{
    if (m < 0 || m > 32) return -1;
    for (int i = 0; i < m && r; i++) r = r->fils[a >> (31 - i) & 1];
    if (!r || r->passerelle < 0) return -1;
    r->passerelle = -1;
    return 0;
}
int rt_cherche(const struct nrt *r, uint32_t a)
{
    int p = -1;
    for (int i = 0; r; i++) {
        if (r->passerelle >= 0) p = r->passerelle;
        if (i == 32) break;
        r = r->fils[a >> (31 - i) & 1];
    }
    return p;
}
void rt_detruit(struct nrt *r) { if (r) { rt_detruit(r->fils[0]); rt_detruit(r->fils[1]); free(r); } }
