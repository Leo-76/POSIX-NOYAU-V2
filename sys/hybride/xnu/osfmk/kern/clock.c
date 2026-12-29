/* les horloges a la maniere de Mach : lire, attendre une echeance.
   Le calendrier part de l'heure de la puce CMOS, lue une fois au demarrage (en UTC sous QEMU). */
#include "../../xnu.h"

#define NS_PAR_TIC (NSEC_PER_SEC / HZ)

uint64_t heure_boot_tics;                /* tics depuis 1970 au demarrage */

static unsigned cmos(uint8_t r) { outb(0x70, r); return inb(0x71); }
static unsigned lit(uint8_t r) { unsigned v = cmos(r); return cmos(0x0B) & 4 ? v : (v >> 4) * 10 + (v & 15); }

void clock_init(void)
{
    while (cmos(0x0A) & 0x80) { }                            /* mise a jour en cours */
    unsigned s = lit(0), mi = lit(2), h = lit(4) , j = lit(7), mo = lit(8), an = 2000 + lit(9);
    /* jours depuis 1970 (calendrier gregorien, annee commencant en mars) */
    unsigned a = an - (mo <= 2), m = mo > 2 ? mo - 3 : mo + 9;
    uint64_t jours = 365ull * a + a / 4 - a / 100 + a / 400 + (153 * m + 2) / 5 + j - 1 - 719468;
    heure_boot_tics = (jours * 86400 + h * 3600 + mi * 60 + s) * HZ - tics;
}

static uint64_t tics_de(int horloge) { return horloge == CALENDAR_CLOCK ? heure_boot_tics + tics : tics; }

/* rend un code KERN_ ; adresse : un temps en nanosecondes */
long sys_mach_clock(int op, int horloge, uint64_t adresse)
{
    if (horloge != SYSTEM_CLOCK && horloge != CALENDAR_CLOCK) return KERN_INVALID_ARGUMENT;
    uint64_t ns;
    if (op == MACH_CLOCK_LIT) {
        ns = tics_de(horloge) * NS_PAR_TIC;
        return copie_vers(adresse, &ns, sizeof ns) ? -EFAULT : KERN_SUCCESS;
    }
    if (op != MACH_CLOCK_ATTEND) return KERN_INVALID_ARGUMENT;
    if (copie_de(&ns, adresse, sizeof ns)) return -EFAULT;
    uint64_t voulu = ns / NS_PAR_TIC + (ns % NS_PAR_TIC != 0), la = tics_de(horloge);
    if (voulu <= la) return KERN_SUCCESS;
    uint64_t fin = tics + (voulu - la);
    static char canal[PMAX];
    while (tics < fin) dort_jusqua(&canal[pid_courant], fin);
    return KERN_SUCCESS;
}
