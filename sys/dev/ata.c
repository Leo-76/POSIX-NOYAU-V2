/* Disque IDE (ATA) maitre du premier canal, en mode programme (PIO), sans interruption */
#include "k.h"
#include "ata/ata_init.c"
#include "ata/ata_lit.c"
#include "ata/ata_ecrit.c"
#include "ata/ata_vide_cache.c"

/* le disque des fichiers et de l'echange : l'IDE s'il y en a un, sinon le disque SATA */
static int sur_sata;
int bloc_sur_sata(void) { return sur_sata; }
u32 bloc_init(void)
{
    u32 n = ata_init();
    if (n) { sur_sata = 0; return n; }
    n = sata_secteurs();
    sur_sata = n != 0;
    return n;
}
int bloc_lit(u32 lba, void *d, int n) { return sur_sata ? sata_lit(lba, d, n) : ata_lit(lba, d, n); }
int bloc_ecrit(u32 lba, const void *s, int n) { return sur_sata ? sata_ecrit(lba, s, n) : ata_ecrit(lba, s, n); }
void bloc_vide_cache(void) { if (sur_sata) sata_vide(); else ata_vide_cache(); }
