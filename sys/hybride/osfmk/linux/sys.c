/* prctl et sysinfo, comme kernel/sys.c de Linux */
#include "linux.h"
#include "buddy.h"
#include "xnu.h"

long sys_prctl(int option, uint64_t arg)
{
    char nom[16];
    switch (option) {
    case PR_SET_PDEATHSIG:
        if (arg >= NSIG_) return -EINVAL;
        courant->sig_pere = (int)arg;
        courant->pere = table.p[pid_courant].parent;
        return 0;
    case PR_GET_PDEATHSIG:
        return copie_vers(arg, &courant->sig_pere, sizeof courant->sig_pere) ? -EFAULT : 0;
    case PR_SET_NAME:               /* au plus 15 caracteres, le reste est coupe */
        for (int i = 0; i < 16; i++) {
            if (i == 15) nom[i] = 0;
            else if (copie_de(&nom[i], arg + (uint64_t)i, 1)) return -EFAULT;
            if (!nom[i]) break;
        }
        strlcpy(courant->nom, nom, sizeof courant->nom);
        return 0;
    case PR_GET_NAME:
        memset(nom, 0, sizeof nom);
        strlcpy(nom, courant->nom, sizeof nom);
        return copie_vers(arg, nom, sizeof nom) ? -EFAULT : 0;
    }
    return -EINVAL;
}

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
