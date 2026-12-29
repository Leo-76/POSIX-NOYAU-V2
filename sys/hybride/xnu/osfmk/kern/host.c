/* l'hote vu a la maniere de Mach : description de la machine, memoire et charge moyenne */
#include "../../xnu.h"
#include "../../../import/design/buddy.h"

static int charge[3];                    /* x LOAD_SCALE */

/* toutes les cinq secondes, on compte les fils prets et on lisse sur 1, 5 et 15 minutes
   (dans V1 ce releve est dans sys/gnu/kern/mach_factor.c) */
void host_horloge(void)
{
    static const int ancien[3] = { 920, 983, 994 };          /* exp(-5/60), exp(-5/300), exp(-5/900), x1000 */
    if (tics % (5 * HZ)) return;
    int n = 0;
    for (int i = 0; i < NPROC; i++) n += ordo.p[i].etat == P_PRET || ordo.p[i].etat == P_COURANT;
    for (int k = 0; k < 3; k++) charge[k] = (charge[k] * ancien[k] + n * LOAD_SCALE * (1000 - ancien[k])) / 1000;
}
void charge_lit(struct host_load_info *c) { memcpy(c->avenrun, charge, sizeof charge); }

/* genre : HOST_BASIC_INFO, HOST_VM_INFO ou HOST_LOAD_INFO ; rend le nombre d'octets ecrits */
long sys_host_info(uint64_t genre, uint64_t adresse, uint64_t taille)
{
    union { struct host_basic_info base; struct vm_statistics vm; struct host_load_info charge; } u;
    uint64_t n;
    memset(&u, 0, sizeof u);
    if (genre == HOST_BASIC_INFO) {
        u.base.max_cpus = u.base.avail_cpus = 1;
        u.base.memory_size = (uint64_t)BD_PAGES * PAGE;
        n = sizeof u.base;
    } else if (genre == HOST_VM_INFO) {
        u.vm.free_count = (unsigned long)pages_libres();
        u.vm.active_count = BD_PAGES - (unsigned long)pages_libres();
        u.vm.faults = vm_fautes;
        u.vm.pageins = vm_retours;
        u.vm.pageouts = vm_evictions;
        u.vm.fork_copies = vm_copies;
        n = sizeof u.vm;
    } else if (genre == HOST_LOAD_INFO) {
        charge_lit(&u.charge);
        n = sizeof u.charge;
    } else return -EINVAL;
    if (taille < n) return -EINVAL;
    return copie_vers(adresse, &u, n) ? -EFAULT : (long)n;
}
