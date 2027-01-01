/* sysinfo : duree de marche, charge, memoire, nombre de fils */
#include "linux.h"
#include "mach/mach_host.h"

long sys_sysinfo(u64 u)
{
    struct sysinfo s;
    struct host_load_info c;
    memset(&s, 0, sizeof s);
    charge_lit(&c);
    s.uptime = (long)(tics / HZ);
    for (int i = 0; i < 3; i++) s.loads[i] = (u64)c.avenrun[i] * 65536 / LOAD_SCALE;
    s.totalram = pages_totales() * PAGE;
    s.freeram = pages_libres() * PAGE;
    for (int i = 0; i < NFIL; i++) s.procs += fils[i].etat != F_LIBRE;
    s.mem_unit = 1;
    return copyout(u, &s, sizeof s) ? -EFAULT : 0;
}
