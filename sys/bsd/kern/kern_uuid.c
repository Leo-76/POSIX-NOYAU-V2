/* uuidgen(2) : identifiants uniques de version 4 (tires au hasard, RFC 9562), a la maniere de BSD */
#include "k.h"
#include "sys/uuid.h"

long sys_uuidgen(u64 adresse, int n)
{
    if (n < 1 || n > UUID_MAX) return -EINVAL;
    for (int i = 0; i < n; i++) {
        struct uuid u;
        long r = entropie_lit(u.o, sizeof u.o);
        if (r < 0) return r;
        u.o[6] = (u.o[6] & 0x0f) | 0x40;            /* version 4 */
        u.o[8] = (u.o[8] & 0x3f) | 0x80;            /* variante */
        if (copyout(adresse + i * sizeof u, &u, sizeof u)) return -EFAULT;
    }
    return 0;
}
