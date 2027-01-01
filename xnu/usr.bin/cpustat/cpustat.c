/* cpustat : l'emploi du processeur depuis le demarrage, lu par host_statistics */
#include "libc.h"
#include <mach/mach_host.h>

int main(int ac, char **av)
{
    (void)av;
    if (ac != 1) { dprintf(2, "usage: cpustat\n"); return 1; }
    struct host_cpu_load_info c;
    mach_msg_type_number_t n = HOST_CPU_LOAD_INFO_COUNT;
    if (host_statistics(mach_host_self(), HOST_CPU_LOAD_INFO, (host_info_t)&c, &n) != KERN_SUCCESS) {
        dprintf(2, "cpustat: le noyau ne repond pas\n");
        return 1;
    }
    unsigned long total = 0;
    for (int i = 0; i < CPU_STATE_MAX; i++) total += c.cpu_ticks[i];
    static const char *const noms[] = { "programme", "noyau", "repos" };
    for (int i = 0; i < 3; i++)
        printf("%-10s %10u tics %3lu %%\n", noms[i], c.cpu_ticks[i], total ? c.cpu_ticks[i] * 100UL / total : 0);
    return fflush(stdout) != 0;
}
