/* inventaire des ports et des semaphores visibles, un par appel */
#include "ipc_port.h"
#include "mach/port_info.h"

/* index : 0 a NPORT-1 pour les ports, puis les semaphores ; rend un code KERN_ */
long sys_mach_objet(u64 uindex, u64 uobjet)
{
    int i;
    if (copyin(&i, uindex, sizeof i)) return -EFAULT;
    if (i < 0) return KERN_INVALID_ARGUMENT;
    for (; i < NPORT + SEMAPHORE_MAX; i++) {
        struct mach_objet o;
        memset(&o, 0, sizeof o);
        if (i < NPORT) {
            struct ipc_port *p = ipc_port_case(i);
            if (!p->nom || (cur->euid && cur->euid != p->uid)) continue;
            o.genre = OBJET_PORT; o.pid = p->pid; o.uid = p->uid; o.nom = p->nom; o.valeur = p->ecrits - p->lus;
            strlcpy(o.inscrit, p->inscrit, sizeof o.inscrit);
        } else if (!semaphore_objet(i - NPORT, &o)) continue;
        i++;
        return copyout(uobjet, &o, sizeof o) || copyout(uindex, &i, sizeof i) ? -EFAULT : KERN_SUCCESS;
    }
    return KERN_INVALID_ARGUMENT;
}
