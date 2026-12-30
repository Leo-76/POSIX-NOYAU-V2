/* tri : qsort et bsearch sur des structures, puis un crible d'Eratosthene. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct ville {
    const char *nom;
    int habitants;          /* en milliers, valeurs d'exemple */
};

static int par_nom(const void *a, const void *b)
{
    return strcmp(((const struct ville *)a)->nom, ((const struct ville *)b)->nom);
}

static int par_taille(const void *a, const void *b)
{
    int x = ((const struct ville *)a)->habitants, y = ((const struct ville *)b)->habitants;
    return (x < y) - (x > y);   /* la plus grande d'abord */
}

int main(void)
{
    struct ville v[] = { { "Lille", 236 }, { "Paris", 2100 }, { "Nantes", 320 }, { "Lyon", 520 } };
    size_t n = sizeof v / sizeof v[0];

    qsort(v, n, sizeof v[0], par_taille);
    for (size_t i = 0; i < n; i++)
        printf("%-8s %5d\n", v[i].nom, v[i].habitants);

    qsort(v, n, sizeof v[0], par_nom);
    struct ville cle = { "Nantes", 0 };
    struct ville *t = bsearch(&cle, v, n, sizeof v[0], par_nom);
    if (t)
        printf("trouve %s au rang %d\n", t->nom, (int)(t - v));

    int limite = 10000, premiers = 0, dernier = 0;
    char *barre = calloc(limite, 1);
    if (!barre) {
        perror("calloc");
        return 1;
    }
    for (int i = 2; i < limite; i++) {
        if (barre[i])
            continue;
        premiers++;
        dernier = i;
        for (int j = i * i; j < limite; j += i)
            barre[j] = 1;
    }
    free(barre);
    printf("%d nombres premiers sous %d, le dernier est %d\n", premiers, limite, dernier);
    return 0;
}
