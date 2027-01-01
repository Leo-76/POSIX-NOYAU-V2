/* l'emploi du processeur a la maniere de Mach : tics passes en mode programme, dans le noyau, au repos */
#include "k.h"
#include "mach/mach_host.h"

void processor_charge(struct host_cpu_load_info *c)
{
    c->cpu_ticks[CPU_STATE_USER] = tics_utilisateur;
    c->cpu_ticks[CPU_STATE_SYSTEM] = tics_noyau;
    c->cpu_ticks[CPU_STATE_IDLE] = tics_repos;
    c->cpu_ticks[CPU_STATE_NICE] = 0;               /* non compte a part */
}
