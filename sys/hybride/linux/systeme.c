/* sysinfo : duree de marche, charge, memoire, nombre de processus */
#include "linux.h"
#include "../xnu/xnu.h"
#include "../import/design/buddy.h"

long sys_sysinfo(uint64_t u)
{
    struct sysinfo s;
    struct host_load_info c;
    memset(&s, 0, sizeof s);
    charge_lit(&c);
    s.uptime = (long)(tics / HZ);
    for (int i = 0; i < 3; i++) s.loads[i] = (uint64_t)c.avenrun[i] * 65536 / LOAD_SCALE;
    s.totalram = (uint64_t)BD_PAGES * PAGE;
    s.freeram = (uint64_t)pages_libres() * PAGE;
    for (int i = 1; i < PMAX; i++) s.procs += table.p[i].etat != E_LIBRE;
    return copie_vers(u, &s, sizeof s) ? -EFAULT : 0;
}
