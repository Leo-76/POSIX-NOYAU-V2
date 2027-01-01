/* zprint : les reserves du noyau, lues par host_zone_info */
#include "libc.h"
#include <mach/zone_info.h>

int main(int ac, char **av)
{
    (void)av;
    if (ac != 1) { dprintf(2, "usage: zprint\n"); return 1; }
    struct zone_info z[ZONE_NOMBRE];
    mach_msg_type_number_t n = ZONE_NOMBRE;
    if (host_zone_info(mach_host_self(), z, &n) != KERN_SUCCESS) {
        dprintf(2, "zprint: le noyau ne repond pas\n");
        return 1;
    }
    printf("%-14s %10s %10s %10s\n", "zone", "element", "prevus", "occupes");
    for (unsigned i = 0; i < n; i++) printf("%-14s %10lu %10lu %10lu\n", z[i].nom, z[i].taille, z[i].total, z[i].pris);
    return fflush(stdout) != 0;
}
