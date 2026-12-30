/* etat : l'etat de la memoire et de l'echange sur disque */
#include "libc.h"
#include <sys/sysctl.h>

static unsigned long valeur(const char *nom)
{
    unsigned long v = 0;                /* sysctlbyname rend un nombre en binaire */
    size_t n = sizeof v;
    return sysctlbyname(nom, &v, &n, NULL, 0) ? 0 : v;
}

int main(int ac, char **av)
{
    (void)av;
    if (ac != 1) { dprintf(2, "usage: etat\n"); return 1; }
    printf("memoire : %lu pages libres sur %lu\n", valeur("vm.page_free_count"), valeur("vm.page_count"));
    printf("echange : %lu cases libres sur %lu, %lu pages sorties, %lu revenues\n", valeur("vm.swap_free_pages"),
           valeur("vm.swap_pages"), valeur("vm.swapouts"), valeur("vm.swapins"));
    return fflush(stdout) != 0;
}
