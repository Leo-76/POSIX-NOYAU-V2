/* noms a la maniere du MIB de XNU : lecture seule */
#include "../../xnu.h"

enum { MIB_VENDEUR, MIB_MARQUE, MIB_FAMILLE, MIB_MODELE, MIB_TBFREQ, MIB_PORTS, MIB_SEMAPHORES, N };
static const char *const noms[N] = {
    "machdep.cpu.vendor", "machdep.cpu.brand_string", "machdep.cpu.family", "machdep.cpu.model",
    "hw.tbfrequency", "kern.ipc.mach_ports", "kern.ipc.mach_semaphores" };

static void cpuid(uint32_t feuille, uint32_t r[4])
{
    __asm__ volatile("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(feuille), "c"(0));
}
static void nombre(char *t, uint64_t n) { ksnprintf(t, 24, "%lu", (unsigned long)n); }
static void lit(int k, struct sysctl_val *v)
{
    uint32_t r[4];
    strlcpy(v->nom, noms[k], sizeof v->nom);
    switch (k) {
    case MIB_VENDEUR:
        cpuid(0, r);
        memcpy(v->val, &r[1], 4); memcpy(v->val + 4, &r[3], 4); memcpy(v->val + 8, &r[2], 4);
        break;
    case MIB_MARQUE:
        cpuid(0x80000000u, r);
        if (r[0] < 0x80000004u) { strlcpy(v->val, "inconnu", sizeof v->val); break; }
        for (int i = 0; i < 3; i++) { cpuid(0x80000002u + (uint32_t)i, r); memcpy(v->val + 16 * i, r, 16); }
        break;
    case MIB_FAMILLE: case MIB_MODELE: {
        cpuid(1, r);
        uint32_t fam = r[0] >> 8 & 15, mod = r[0] >> 4 & 15;
        if (fam == 6 || fam == 15) mod |= (r[0] >> 16 & 15) << 4;
        if (fam == 15) fam += r[0] >> 20 & 255;
        nombre(v->val, k == MIB_FAMILLE ? fam : mod);
        break;
    }
    case MIB_TBFREQ: nombre(v->val, NSEC_PER_SEC); break;       /* les horloges comptent des nanosecondes */
    case MIB_PORTS: nombre(v->val, 32); break;
    case MIB_SEMAPHORES: nombre(v->val, SEMAPHORE_MAX); break;
    }
}
/* rang >= 0 le choisit, -1 le champ nom */
long sys_mib(uint64_t adresse, long rang)
{
    struct sysctl_val v;
    if (rang < -1) return -EINVAL;
    if (rang == -1) {
        if (copie_de(&v, adresse, sizeof v)) return -EFAULT;
        v.nom[sizeof v.nom - 1] = 0;
        for (rang = 0; rang < N && strcmp(noms[rang], v.nom); rang++) { }
    }
    if (rang >= N) return -ENOENT;
    memset(&v, 0, sizeof v);
    lit((int)rang, &v);
    return copie_vers(adresse, &v, sizeof v) ? -EFAULT : 0;
}
