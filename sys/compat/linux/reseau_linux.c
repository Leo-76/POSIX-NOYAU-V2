/* sendmmsg et recvmmsg : plusieurs messages en un appel, par sendmsg et recvmsg */
#include "linux.h"

struct mm { struct msghdr entete; unsigned int longueur; };    /* comme struct mmsghdr */

static long plusieurs(struct cadre *c, u64 appel)
{
    struct cadre garde = *c;            /* les registres sont rendus : l'appel peut etre relance */
    u64 v = c->rsi, nb = c->rdx, drapeaux = c->r10, i;
    long r = 0;
    if (nb > 64) nb = 64;
    for (i = 0; i < nb; i++) {
        u64 ici = v + i * sizeof(struct mm);
        c->rax = appel; c->rsi = ici; c->rdx = drapeaux & ~(u64)MSG_WAITFORONE;
        r = sock_appel(c);
        if (r < 0) break;
        unsigned int l = (unsigned int)r;
        if (copyout(ici + sizeof(struct msghdr), &l, sizeof l)) { r = -EFAULT; break; }
        if (drapeaux & MSG_WAITFORONE) drapeaux |= MSG_DONTWAIT;
    }
    *c = garde;
    return i ? (long)i : r < 0 ? r : 0;
}

long sys_sendmmsg(struct cadre *c) { return plusieurs(c, SYS_sendmsg); }
long sys_recvmmsg(struct cadre *c) { return plusieurs(c, SYS_recvmsg); }
