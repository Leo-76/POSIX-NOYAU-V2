/* Disque IDE (ATA) maitre du premier canal, en mode programme (PIO), sans interruption */
#include "k.h"
#include "ata/ata_init.c"
#include "ata/ata_lit.c"
#include "ata/ata_ecrit.c"
#include "ata/ata_vide_cache.c"

/* le disque des fichiers et de l'echange : l'IDE s'il y en a un, sinon le SATA, sinon le NVMe */
static enum { SUR_IDE, SUR_SATA, SUR_NVME } sur;
int bloc_sur_sata(void) { return sur == SUR_SATA; }
int bloc_sur_nvme(void) { return sur == SUR_NVME; }
int bloc_sur_ide(void) { return sur == SUR_IDE; }
u32 bloc_init(void)
{
    u32 n = ata_init();
    if (n) { sur = SUR_IDE; return n; }
    if ((n = sata_secteurs())) { sur = SUR_SATA; return n; }
    if ((n = nvme_secteurs())) { sur = SUR_NVME; return n; }
    return 0;
}
int bloc_lit(u32 lba, void *d, int n) { return sur == SUR_SATA ? sata_lit(lba, d, n) : sur == SUR_NVME ? nvme_lit(lba, d, n) : ata_lit(lba, d, n); }
int bloc_ecrit(u32 lba, const void *s, int n) { return sur == SUR_SATA ? sata_ecrit(lba, s, n) : sur == SUR_NVME ? nvme_ecrit(lba, s, n) : ata_ecrit(lba, s, n); }
void bloc_vide_cache(void) { if (sur == SUR_SATA) sata_vide(); else if (sur == SUR_NVME) nvme_vide(); else ata_vide_cache(); }
