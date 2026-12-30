/* /dev/disque : le disque IDE brut, pour mkfs et les verifications. Ecriture refusee tant qu'il est monte. */
#include "pilote.h"

static u64 secteurs;
static u8 tampon[PAGE];

static int sonde(void) { secteurs = ata_init(); return secteurs ? 0 : -ENODEV; }
static long transfert(struct file *f, u8 *u, u64 n, int ecriture)
{
    u64 fin = secteurs * 512, fait = 0;
    if (ecriture && !bloc_sur_sata() && fs_disque_monte()) return -EBUSY;
    if (f->off >= fin) return ecriture && n ? -ENOSPC : 0;
    if (n > fin - f->off) n = fin - f->off;
    while (fait < n) {
        u64 lba = f->off / 512, dans = f->off % 512, k = PAGE - dans;
        if (k > n - fait) k = n - fait;
        u32 ns = (dans + k + 511) / 512;
        if ((!ecriture || dans || (dans + k) % 512) && ata_lit(lba, tampon, ns)) break;
        if (ecriture) {
            memcpy(tampon + dans, u + fait, k);
            if (ata_ecrit(lba, tampon, ns)) break;
        } else memcpy(u + fait, tampon + dans, k);
        fait += k;
        f->off += k;
    }
    if (ecriture && fait) ata_vide_cache();
    return fait || !n ? (long)fait : -EIO;
}
static long lit(struct file *f, u8 *u, u64 n) { return transfert(f, u, n, 0); }
static long ecrit(struct file *f, const u8 *u, u64 n) { return transfert(f, (u8 *)u, n, 1); }
const struct pilote pilote_disque = { "/dev/disque", 0600, sonde, lit, ecrit, NULL, 1 };
