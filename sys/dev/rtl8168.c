/* Carte reseau Realtek RTL8111/8168 (10ec:8168), d'apres la fiche technique publique du fabricant.
   Reprise de POSIX-NOYAU-V1. QEMU n'emule pas cette puce : aucun essai automatique. Avec la V1, sur
   une seule machine reelle, la carte a obtenu une adresse par DHCP. Plusieurs revisions demandent en
   plus des reglages de l'interface physique ou un microcode, absents ici. Sans interruption ;
   dev/reseau.c l'appelle s'il n'y a pas d'e1000. */
#include "pilote.h"
#include "reseau_dev.h"

#define NRX 16
#define NTX 8
#define TAMPON 1536
/* registres */
#define IDR       0x00
#define TNPDS     0x20
#define CR        0x37          /* 4 : remise a zero, 3 : reception, 2 : emission */
#define TPPOLL    0x38
#define IMR       0x3C
#define ISR       0x3E
#define TCR       0x40
#define RCR       0x44
#define CR9346    0x50          /* verrou des registres de configuration */
#define PHYSTATUS 0x6C
#define RMS       0xDA
#define RDSAR     0xE4
#define MTPS      0xEC
/* premier mot d'un descripteur */
#define OWN  (1u << 31)         /* a la carte */
#define EOR  (1u << 30)         /* dernier de l'anneau */
#define FS   (1u << 29)
#define LS   (1u << 28)
#define RES  (1u << 21)         /* trame recue avec une erreur */

struct desc { u32 opts1, opts2; u64 adr; };
static volatile struct desc rx[NRX] __attribute__((aligned(256)));
static volatile struct desc tx[NTX] __attribute__((aligned(256)));
static u8 tampons_rx[NRX][TAMPON] __attribute__((aligned(8))), tampons_tx[NTX][TAMPON] __attribute__((aligned(8)));
static volatile u8 *reg;
static u32 prochain_rx, prochain_tx;

static u8 r8(int o) { return reg[o]; }
static void w8(int o, u8 v) { reg[o] = v; }
static void w16(int o, u16 v) { *(volatile u16 *)(reg + o) = v; }
static void w32(int o, u32 v) { *(volatile u32 *)(reg + o) = v; }

static void rend(u32 i)
{
    rx[i].opts2 = 0;
    barriere();
    rx[i].opts1 = OWN | (i == NRX - 1 ? EOR : 0) | TAMPON;
}

static int choix(const struct pci *p) { return p->vendeur == 0x10EC && p->produit == 0x8168; }
int rtl8168_sonde(u8 *mac)
{
    struct pci p;
    if (pci_trouve(choix, &p)) return -ENODEV;
    pci_active(&p);
    u64 base = pci_lit(&p, 0x18) & ~0xFu;               /* troisieme zone : les registres en memoire */
    if ((pci_lit(&p, 0x18) & 6) == 4) base |= (u64)pci_lit(&p, 0x1C) << 32;
    if (!(reg = mmio(base, 0x1000))) return -ENODEV;
    w16(IMR, 0);
    w8(CR, 0x10);
    for (int i = 0; r8(CR) & 0x10; i++) {
        if (i == 1000000) { reg = 0; return -EIO; }
        inb(0x80);
    }
    w16(ISR, 0xFFFF);
    for (int i = 0; i < 6; i++) mac[i] = r8(IDR + i);
    w8(CR9346, 0xC0);
    for (u32 i = 0; i < NRX; i++) rx[i].adr = (u64)tampons_rx[i], rend(i);
    for (u32 i = 0; i < NTX; i++) tx[i].adr = (u64)tampons_tx[i], tx[i].opts1 = i == NTX - 1 ? EOR : 0;
    w16(RMS, TAMPON);
    w8(MTPS, 0x3B);
    w32(TNPDS + 4, (u64)tx >> 32); w32(TNPDS, (u32)(u64)tx);
    w32(RDSAR + 4, (u64)rx >> 32); w32(RDSAR, (u32)(u64)rx);
    w8(CR, 0x0C);
    w32(TCR, 3u << 24 | 7u << 8);
    w32(RCR, 7u << 13 | 7u << 8 | 1u << 3 | 1u << 1);   /* diffusion et notre adresse */
    w8(CR9346, 0);
    kprintf("[noyau] RTL8111/8168 : lien %s\n", r8(PHYSTATUS) & 2 ? "actif" : "absent");
    return 0;
}

/* copie la trame suivante (sans son CRC) ; rend sa longueur, ou 0 */
u32 rtl8168_recoit(u8 *trame)
{
    for (int k = 0; k < NRX; k++) {
        u32 i = prochain_rx, o = rx[i].opts1;
        if (o & OWN) return 0;
        barriere();
        u32 l = o & 0x3FFF;
        int bonne = (o & (FS | LS)) == (FS | LS) && !(o & RES) && l >= 18 && l <= TRAME_MAX + 4;
        if (bonne) memcpy(trame, tampons_rx[i], l - 4);
        rend(i);
        prochain_rx = (i + 1) % NRX;
        if (bonne) return l - 4;
    }
    return 0;
}

int rtl8168_envoie(const u8 *u, u32 n)
{
    u32 i = prochain_tx;
    if (tx[i].opts1 & OWN) return -EAGAIN;
    memcpy(tampons_tx[i], u, n);
    u32 l = n;
    while (l < 60) tampons_tx[i][l++] = 0;              /* longueur minimale d'Ethernet */
    tx[i].opts2 = 0;
    barriere();
    tx[i].opts1 = OWN | FS | LS | (i == NTX - 1 ? EOR : 0) | l;
    barriere();
    prochain_tx = (i + 1) % NTX;
    w8(TPPOLL, 0x40);
    for (int k = 0; k < 100000 && tx[i].opts1 & OWN; k++) inb(0x80);
    return tx[i].opts1 & OWN ? -EIO : (int)n;
}
