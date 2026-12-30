/* les horloges a la maniere de Mach : lire, attendre une echeance */
#include "k.h"
#include "mach/clock.h"

#define NS_PAR_TIC (NSEC_PER_SEC / HZ)

static u64 tics_de(int horloge) { return horloge == CALENDAR_CLOCK ? (u64)heure_boot * HZ + heure_frac + tics : tics; }

/* rend un code KERN_ ; adresse : un temps en nanosecondes */
long sys_mach_clock(int op, int horloge, u64 adresse)
{
    if (horloge != SYSTEM_CLOCK && horloge != CALENDAR_CLOCK) return KERN_INVALID_ARGUMENT;
    u64 ns;
    if (op == MACH_CLOCK_LIT) {
        ns = tics_de(horloge) * NS_PAR_TIC;
        return copyout(adresse, &ns, sizeof ns) ? -EFAULT : KERN_SUCCESS;
    }
    if (op != MACH_CLOCK_ATTEND) return KERN_INVALID_ARGUMENT;
    if (copyin(&ns, adresse, sizeof ns)) return -EFAULT;
    u64 voulu = ns / NS_PAR_TIC + (ns % NS_PAR_TIC != 0), la = tics_de(horloge);
    if (voulu <= la) return KERN_SUCCESS;
    /* l'echeance est convertie une fois : un reglage de l'heure pendant l'attente ne la deplace pas */
    u64 fin = tics + (voulu - la);
    while (tics < fin) {
        moi->reveil = fin;
        int coupe = dormir(&moi->reveil);
        moi->reveil = 0;
        if (coupe && tics < fin) return KERN_ABORTED;
    }
    return KERN_SUCCESS;
}
