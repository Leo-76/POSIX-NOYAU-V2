/* Disque SATA par un controleur AHCI : le premier disque trouve devient /dev/sata (acces par octets).
   Une commande a la fois, attente active, transfert par une page. */
#include "pilote.h"

#define SECTEUR 512
/* registres d'un port */
#define CLB 0x00
#define FB  0x08
#define IS  0x10
#define IE  0x14
#define CMD 0x18
#define TFD 0x20
#define SIG 0x24
#define SSTS 0x28
#define SERR 0x30
#define CI  0x38

static volatile u8 *port;
static u64 secteurs;
static u8 liste[1024] __attribute__((aligned(1024)));
static u8 recu[256] __attribute__((aligned(256)));
static u8 commande_[256] __attribute__((aligned(128)));
static u8 page[PAGE] __attribute__((aligned(PAGE)));

static u32 r(volatile u8 *b, int o) { return *(volatile u32 *)(b + o); }
static void w(volatile u8 *b, int o, u32 v) { *(volatile u32 *)(b + o) = v; }
static int attend(int o, u32 masque)
{
    for (int i = 0; i < 2000000; i++) {
        if (!(r(port, o) & masque)) return 0;
        inb(0x80);
    }
    return -EIO;
}

/* une commande ATA ; n secteurs au plus 8, depuis ou vers tampon (une page contigue, dans le noyau) */
static int envoie(u8 ata, u64 lba, u32 n, int ecriture, void *tampon)
{
    u32 octets = ata == 0xEC ? SECTEUR : n * SECTEUR;
    memset(commande_, 0, sizeof commande_);
    u8 *c = commande_;
    c[0] = 0x27; c[1] = 0x80; c[2] = ata;
    for (int i = 0; i < 3; i++) c[4 + i] = lba >> (8 * i), c[8 + i] = lba >> (8 * (i + 3));
    c[7] = 0x40; c[12] = n;
    u32 *prd = (u32 *)(commande_ + 0x80);
    prd[0] = (u32)(u64)tampon; prd[3] = octets ? octets - 1 : 0;
    u32 *h = (u32 *)liste;
    h[0] = 5 | (ecriture ? 1u << 6 : 0) | (octets ? 1u << 16 : 0);
    h[1] = 0; h[2] = (u32)(u64)commande_; h[3] = 0;
    if (attend(TFD, 0x88)) return -EIO;
    w(port, IS, ~0u);
    barriere();
    w(port, CI, 1);
    if (attend(CI, 1)) return -EIO;
    barriere();
    return (r(port, TFD) & 0x21) || (r(port, IS) & (1u << 30)) ? -EIO : 0;
}

static int choix(const struct pci *p) { return p->classe == 0x010601; }
static int sonde(void)
{
    struct pci p;
    if (pci_trouve(choix, &p)) return -ENODEV;
    pci_active(&p);
    volatile u8 *abar = mmio(pci_lit(&p, 0x24) & ~0xFu, 0x2000);
    if (!abar) return -ENODEV;
    w(abar, 0x04, r(abar, 0x04) | 1u << 31);             /* mode AHCI */
    u32 ports = r(abar, 0x0C);
    for (int i = 0; i < 32; i++) {
        volatile u8 *q = abar + 0x100 + i * 0x80;
        if (!(ports >> i & 1) || (r(q, SSTS) & 0xF) != 3 || r(q, SIG) != 0x101) continue;
        port = q;
        w(port, CMD, r(port, CMD) & ~1u);                 /* arret avant de changer les tables */
        if (attend(CMD, 1u << 15)) return -EIO;
        w(port, CMD, r(port, CMD) & ~(1u << 4));
        if (attend(CMD, 1u << 14)) return -EIO;
        w(port, CLB, (u32)(u64)liste); w(port, CLB + 4, 0);
        w(port, FB, (u32)(u64)recu); w(port, FB + 4, 0);
        w(port, SERR, ~0u); w(port, IS, ~0u); w(port, IE, 0);
        w(port, CMD, r(port, CMD) | 1u << 4);
        if (attend(TFD, 0x88)) return -EIO;
        w(port, CMD, r(port, CMD) | 1u);
        if (envoie(0xEC, 0, 0, 0, page)) return -EIO;
        const u16 *id = (const u16 *)page;
        for (int k = 3; k >= 0; k--) secteurs = secteurs << 16 | id[100 + k];
        if (!secteurs) return -EIO;
        kprintf("[noyau] disque SATA : %u Mo, /dev/sata\n", secteurs / 2048);
        return 0;
    }
    return -ENODEV;
}

/* copie entre le programme et le disque, a partir de la position du fichier */
static long transfert(struct file *f, u8 *u, u64 n, int ecriture)
{
    if (ecriture && bloc_sur_sata() && fs_disque_monte()) return -EBUSY;    /* /disque est sur ce disque */
    u64 fin = secteurs * SECTEUR, fait = 0;
    if (f->off >= fin) return ecriture && n ? -ENOSPC : 0;
    if (n > fin - f->off) n = fin - f->off;
    while (fait < n) {
        u64 lba = f->off / SECTEUR, dans = f->off % SECTEUR, k = PAGE - dans;
        if (k > n - fait) k = n - fait;
        u32 ns = (dans + k + SECTEUR - 1) / SECTEUR;
        /* un secteur entame doit etre lu avant d'etre recrit */
        if ((!ecriture || dans || (dans + k) % SECTEUR) && envoie(0x25, lba, ns, 0, page)) break;
        if (ecriture) {
            memcpy(page + dans, u + fait, k);
            if (envoie(0x35, lba, ns, 1, page)) break;
        } else memcpy(u + fait, page + dans, k);
        fait += k;
        f->off += k;
    }
    if (ecriture && fait && envoie(0xEA, 0, 0, 0, page)) return -EIO;     /* vide le cache du disque */
    return fait || !n ? (long)fait : -EIO;
}
/* pour sys/dev/ata.c (bloc_*) : transferts directs, sans le tampon de /dev/sata, qu'une faute dans
   l'echange ne doit pas ecraser */
u32 sata_secteurs(void) { return secteurs > 0xFFFFFFFFu ? 0xFFFFFFFFu : (u32)secteurs; }
int sata_lit(u32 lba, void *d, int n) { return envoie(0x25, lba, n, 0, d); }
int sata_ecrit(u32 lba, const void *s, int n) { return envoie(0x35, lba, n, 1, (void *)s); }
void sata_vide(void) { envoie(0xEA, 0, 0, 0, page); }
static long lit(struct file *f, u8 *u, u64 n) { return transfert(f, u, n, 0); }
static long ecrit(struct file *f, const u8 *u, u64 n) { return transfert(f, (u8 *)u, n, 1); }
const struct pilote pilote_sata = { "/dev/sata", 0600, sonde, lit, ecrit, NULL, 1 };
