#include "essai.h"
#include "cache.h"
int main(void)
{
    static struct cache c; static unsigned char disque[200 * TBLOC];
    cache_init(&c, disque, 200);
    struct tampon *t = cache_lit(&c, 5);
    t->d[0] = 42; cache_rend(&c, t, 1);
    VERIFIE(disque[5 * TBLOC] == 0 && c.ecritures == 0);          /* differee */
    t = cache_lit(&c, 5); VERIFIE(t->d[0] == 42 && c.lectures == 1); cache_rend(&c, t, 0);
    for (int i = 10; i < 10 + NTAMPONS; i++) cache_rend(&c, cache_lit(&c, i), 0);
    VERIFIE(disque[5 * TBLOC] == 42 && c.ecritures == 1);         /* evince, donc ecrit */
    struct tampon *p[NTAMPONS];
    for (int i = 0; i < NTAMPONS; i++) p[i] = cache_lit(&c, 100 + i);
    VERIFIE(cache_lit(&c, 1) == 0);                               /* tous pris */
    for (int i = 0; i < NTAMPONS; i++) cache_rend(&c, p[i], 0);
    VERIFIE(cache_lit(&c, 200) == 0);
    t = cache_lit(&c, 7); t->d[1] = 9; cache_rend(&c, t, 1); cache_sync(&c);
    VERIFIE(disque[7 * TBLOC + 1] == 9);
    return bilan("cache");
}
