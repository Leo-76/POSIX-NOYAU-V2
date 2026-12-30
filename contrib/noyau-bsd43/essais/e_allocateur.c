#include <stdint.h>
#include "essai.h"
#include "allocateur.h"
int main(void)
{
    static struct alloc a; a_init(&a);
    char *x = a_alloue(&a, 20), *y = a_alloue(&a, 32);
    VERIFIE(x && y && x != y && (uintptr_t)x % 32 == 0);
    VERIFIE(a_libere(&a, x + 1) == -1 && a_libere(&a, x) == 0 && a_alloue(&a, 17) == x);
    char *g = a_alloue(&a, 10000);
    VERIFIE(g && a_libere(&a, g + APAGE) == -1 && a_libere(&a, g) == 0 && a_libere(&a, g) == -1);
    VERIFIE(a_alloue(&a, 0) == 0 && a_alloue(&a, ANPAGES * APAGE) == 0);
    int n = 0; while (a_alloue(&a, 2048)) n++;
    VERIFIE(n == (ANPAGES - 1) * 2);
    return bilan("allocateur");
}
