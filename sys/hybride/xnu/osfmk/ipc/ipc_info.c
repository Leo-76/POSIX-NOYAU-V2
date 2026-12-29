/* inventaire des ports et des semaphores, un par appel */
#include "ipc_port.h"

/* index : 0 a NPORT-1 pour les ports, puis les semaphores ; rend un code KERN_ */
long sys_mach_objet(uint64_t uindex, uint64_t uobjet)
{
    int i;
    if (copie_de(&i, uindex, sizeof i)) return -EFAULT;
    if (i < 0) return KERN_INVALID_ARGUMENT;
    for (; i < NPORT + SEMAPHORE_MAX; i++) {
        struct mach_objet o;
        memset(&o, 0, sizeof o);
        if (i < NPORT) {
            struct ipc_port *p = ipc_port_case(i);
            if (!p->nom) continue;
            o.genre = OBJET_PORT; o.pid = p->pid; o.nom = p->nom; o.valeur = (int)(p->ecrits - p->lus);
            strlcpy(o.inscrit, p->inscrit, sizeof o.inscrit);
        } else if (!semaphore_objet(i - NPORT, &o)) continue;
        i++;
        return copie_vers(uobjet, &o, sizeof o) || copie_vers(uindex, &i, sizeof i) ? -EFAULT : KERN_SUCCESS;
    }
    return KERN_INVALID_ARGUMENT;
}
