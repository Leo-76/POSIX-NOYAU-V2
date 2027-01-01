/* kenv [nom | nom=valeur | -u nom] : l'environnement du noyau */
#include "libc.h"
#include <kenv.h>

int main(int ac, char **av)
{
    static char tout[KENV_MAX * (KENV_MNAMELEN + KENV_MVALLEN + 1)];
    if (ac == 1) {
        int n = kenv(KENV_DUMP, 0, tout, sizeof tout);
        if (n < 0) { perror("kenv"); return 1; }
        for (char *p = tout; p < tout + n; p += strlen(p) + 1) puts(p);
        return fflush(stdout) != 0;
    }
    if (ac == 3 && !strcmp(av[1], "-u")) {
        if (kenv(KENV_UNSET, av[2], 0, 0)) { perror(av[2]); return 1; }
        return 0;
    }
    if (ac != 2 || av[1][0] == '-') { dprintf(2, "usage: kenv [nom | nom=valeur | -u nom]\n"); return 1; }
    char *egal = strchr(av[1], '=');
    if (egal) {
        *egal = 0;
        if (kenv(KENV_SET, av[1], egal + 1, 0)) { perror(av[1]); return 1; }
        return 0;
    }
    char valeur[KENV_MVALLEN];
    if (kenv(KENV_GET, av[1], valeur, sizeof valeur) < 0) { perror(av[1]); return 1; }
    puts(valeur);
    return fflush(stdout) != 0;
}
