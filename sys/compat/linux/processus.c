/* prctl : nom du processus, signal a la mort du pere */
#include "linux.h"

long sys_prctl(int option, u64 arg)
{
    char nom[16];
    switch (option) {
    case PR_SET_PDEATHSIG:
        if (arg >= NSIG) return -EINVAL;
        cur->pdeathsig = (int)arg;
        return 0;
    case PR_GET_PDEATHSIG:
        return copyout(arg, &cur->pdeathsig, sizeof cur->pdeathsig) ? -EFAULT : 0;
    case PR_SET_NAME:               /* au plus 15 caracteres, le reste est coupe */
        for (int i = 0; i < 16; i++) {
            if (i == 15) nom[i] = 0;
            else if (copyin(&nom[i], arg + i, 1)) return -EFAULT;
            if (!nom[i]) break;
        }
        strlcpy(cur->nom, nom, sizeof cur->nom);
        return 0;
    case PR_GET_NAME:
        strlcpy(nom, cur->nom, sizeof nom);
        return copyout(arg, nom, sizeof nom) ? -EFAULT : 0;
    }
    return -EINVAL;
}
