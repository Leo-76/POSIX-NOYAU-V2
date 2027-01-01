/* l'hote vu a la maniere de Mach : description de la machine et compteurs de la memoire */
#include "k.h"
#include "mach/mach_host.h"

struct vm_compteurs vm_compteurs;
void processor_charge(struct host_cpu_load_info *);       /* processor.c */

/* genre : HOST_BASIC_INFO, HOST_VM_INFO, HOST_LOAD_INFO ou HOST_CPU_LOAD_INFO ; rend le nombre d'octets ecrits */
long sys_host_info(u64 genre, u64 adresse, u64 taille)
{
    union { struct host_basic_info base; struct vm_statistics vm; struct host_load_info charge; struct host_cpu_load_info cpu; } u;
    u64 n;
    memset(&u, 0, sizeof u);
    if (genre == HOST_BASIC_INFO) {
        u.base.max_cpus = u.base.avail_cpus = 1;
        u.base.memory_size = pages_totales() * PAGE;
        n = sizeof u.base;
    } else if (genre == HOST_VM_INFO) {
        u.vm.free_count = pages_libres();
        u.vm.active_count = pages_totales() - pages_libres();
        u.vm.faults = vm_compteurs.defauts;
        u.vm.pageins = vm_compteurs.lues;
        u.vm.zero_fill_count = vm_compteurs.donnees;
        u.vm.releases = vm_compteurs.rendues;
        u.vm.fork_copies = vm_compteurs.copies;
        n = sizeof u.vm;
    } else if (genre == HOST_LOAD_INFO) {
        charge_lit(&u.charge);
        n = sizeof u.charge;
    } else if (genre == HOST_CPU_LOAD_INFO) {
        processor_charge(&u.cpu);
        n = sizeof u.cpu;
    } else return -EINVAL;
    if (taille < n) return -EINVAL;
    return copyout(adresse, &u, n) ? -EFAULT : (long)n;
}
