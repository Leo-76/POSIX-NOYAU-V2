/* les taches vues a la maniere de Mach : lecture seule. Le noyau n'a qu'un fil par processus : les
   appels de V1 sur les fils (liste, thread_info) ne sont pas repris. */
#include "../../xnu.h"

/* le processus que nomme une tache, ou 0 */
static int tache(mach_port_t t)
{
    int pid = t == MACH_TASK_SOI ? pid_courant : t & MACH_TASK_PID ? (int)(t & ~MACH_TASK_PID) : 0;
    return pid > 0 && pid < PMAX && procs[pid].vivant ? pid : 0;
}

static long info_tache(int pid, uint64_t adresse)
{
    struct task_basic_info b;
    struct region_info r = { 0, 0, 0, 0, 0 };
    memset(&b, 0, sizeof b);
    while (vm_region_suivante(procs[pid].esp, &r)) {
        b.virtual_size += r.taille;
        b.resident_size += r.pages_presentes * PAGE;
        r.adresse += r.taille;
    }
    b.tics = ordo.p[procs[pid].ordo].tics;
    b.thread_count = 1;
    b.suspend_count = table.p[pid].etat == E_ARRETE;
    return copie_vers(adresse, &b, sizeof b) ? -EFAULT : KERN_SUCCESS;
}

static long region(int pid, uint64_t u)
{
    struct region_info r;
    if (copie_de(&r, u, sizeof r)) return -EFAULT;
    if (!vm_region_suivante(procs[pid].esp, &r)) return KERN_INVALID_ADDRESS;
    return copie_vers(u, &r, sizeof r) ? -EFAULT : KERN_SUCCESS;
}

/* rend un code KERN_ */
long sys_mach_task(int op, unsigned nom, uint64_t adresse)
{
    int pid = tache(nom);
    if (!pid) return KERN_INVALID_ARGUMENT;
    if (op == TACHE_INFO) return info_tache(pid, adresse);
    if (op == TACHE_REGION) return region(pid, adresse);
    return KERN_INVALID_ARGUMENT;
}
