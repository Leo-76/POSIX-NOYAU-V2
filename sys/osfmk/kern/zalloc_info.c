/* les reserves du noyau, vues par host_zone_info a la maniere de Mach : des tables de taille fixe,
   et les pages de memoire. Lecture seule. */
#include "ipc_port.h"
#include "mach/zone_info.h"
#include "mach/port_info.h"       /* SEMAPHORE_MAX */

int semaphore_pris(void);                           /* osfmk/kern/sync_sema.c */
u32 ipc_port_taille(void);                          /* osfmk/ipc/ipc_port.c */

static void zone(struct zone_info *z, const char *nom, u64 taille, u64 total, u64 pris)
{
    strlcpy(z->nom, nom, sizeof z->nom);
    z->taille = taille; z->total = total; z->pris = pris;
}
/* ecrit au plus max zones ; rend leur nombre */
long sys_zone_info(u64 adresse, u64 max)
{
    struct zone_info z[ZONE_NOMBRE];
    u64 p = 0, f = 0, m = 0;
    for (int i = 0; i < NPROC; i++) p += procs[i].etat != LIBRE;
    for (int i = 0; i < NFIL; i++) f += fils[i].etat != F_LIBRE;
    for (int i = 0; i < NPORT; i++) m += ipc_port_case(i)->nom != 0;
    memset(z, 0, sizeof z);
    zone(&z[0], "pages", PAGE, pages_totales(), pages_totales() - pages_libres());
    zone(&z[1], "processus", sizeof procs[0], NPROC, p);
    zone(&z[2], "fils", sizeof fils[0], NFIL, f);
    zone(&z[3], "ports_mach", ipc_port_taille(), NPORT, m);
    zone(&z[4], "semaphores", 0, SEMAPHORE_MAX, semaphore_pris());
    u64 n = max < ZONE_NOMBRE ? max : ZONE_NOMBRE;
    return copyout(adresse, z, n * sizeof z[0]) ? -EFAULT : (long)n;
}
