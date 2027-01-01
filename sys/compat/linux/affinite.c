/* sched_getaffinity, sched_setaffinity et getcpu : la machine n'a qu'un processeur pour ce noyau */
#include "linux.h"

long sys_getaffinity(u64 u)
{
    u64 masque = 1;
    return copyout(u, &masque, sizeof masque) ? -EFAULT : 0;
}

long sys_setaffinity(u64 u)
{
    u64 masque;
    if (copyin(&masque, u, sizeof masque)) return -EFAULT;
    return masque & 1 ? 0 : -EINVAL;    /* le masque doit garder le processeur 0 */
}

long sys_getcpu(u64 u)
{
    unsigned zero = 0;
    return copyout(u, &zero, sizeof zero) ? -EFAULT : 0;
}
