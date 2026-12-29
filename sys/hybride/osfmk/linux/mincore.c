/* mincore */
#include "linux.h"

/* un octet par page : 1 si la page est en memoire ou dans l'echange */
long sys_mincore(uint64_t a, uint64_t taille, uint64_t uvec)
{
    if (a % PAGE) return -EINVAL;
    if (a < UBASE || a >= UFIN || taille > UFIN - a) return -ENOMEM;
    for (uint64_t v = a, i = 0; v < a + taille; v += PAGE, i++) {
        uint8_t la = esp_presente(courant->esp, v) != 0;
        if (!la && !esp_region(courant->esp, v) && !(v >= courant->esp->tas0 && v < courant->esp->tas)) return -ENOMEM;
        if (copie_vers(uvec + i, &la, 1)) return -EFAULT;
    }
    return 0;
}

