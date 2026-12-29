/* prctl : nom du processus, signal a la mort du pere */
#include "linux.h"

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
