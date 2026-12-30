/* getrandom */
#include "k.h"

/* alea : l'instruction RDRAND du processeur ; sinon le repli, plus faible (sys/kern/entropie.c) */
static long alea(u64 u, u64 n)
{
    static int present = -1;
    if (present < 0) {
        u32 a = 1, b, c, d;
        __asm__ volatile("cpuid" : "+a"(a), "=b"(b), "=c"(c), "=d"(d));
        present = c >> 30 & 1;
    }
    if (n > 256) return -EINVAL;
    if (!present) {
        u8 t[256];
        long r = entropie_lit(t, n);
        if (!r && copyout(u, t, n)) r = -EFAULT;
        memset(t, 0, sizeof t);
        return r;
    }
    for (u64 fait = 0; fait < n; fait += 8) {
        u64 v; u8 bon = 0;
        for (int i = 0; i < 10 && !bon; i++) __asm__ volatile("rdrand %0; setc %1" : "=r"(v), "=qm"(bon) :: "cc");
        if (!bon) return -EIO;
        if (copyout(u + fait, &v, n - fait < 8 ? n - fait : 8)) return -EFAULT;
    }
    return 0;
}

long random_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi;
    switch (c->rax) {
    case SYS_getrandom: return alea(a, b);
    }
    return -ENOSYS;
}
