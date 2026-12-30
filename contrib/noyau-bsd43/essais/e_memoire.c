#include "essai.h"
#include "memoire.h"
int main(void)
{
    static struct objet o; struct espace a = { 0 }, b = { 0 }, f;
    VERIFIE(!mm_projette(&a, 0, &o, 0, 1) && !mm_projette(&b, 3, &o, 0, 1));
    mm_ecrit(&a, 5, 11);
    VERIFIE(mm_lit(&b, 3 * MP + 5) == 11 && o.p[0]->d[5] == 11);       /* partage : vu partout */
    VERIFIE(!mm_projette(&a, 1, &o, 1, 0));
    mm_ecrit(&a, MP, 22);
    VERIFIE(mm_lit(&a, MP) == 22 && o.p[1]->d[0] == 0);                 /* prive : le fichier ne change pas */
    mm_projette(&a, 2, 0, 0, 0); mm_ecrit(&a, 2 * MP, 33);
    mm_fork(&a, &f);
    VERIFIE(f.p[2] == a.p[2]);                                          /* pas de copie au fork */
    mm_ecrit(&f, 2 * MP, 44);
    VERIFIE(mm_lit(&a, 2 * MP) == 33 && mm_lit(&f, 2 * MP) == 44 && f.p[2] != a.p[2]);
    mm_ecrit(&f, 0, 55);
    VERIFIE(mm_lit(&a, 0) == 55 && mm_lit(&a, 15 * MP) == -1);
    mm_libere(&a); mm_libere(&b); mm_libere(&f); mm_objet_libere(&o);
    return bilan("memoire");
}
