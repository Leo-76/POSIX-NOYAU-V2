/* Carte Intel 82540EM (celle de QEMU par defaut) : recherche PCI, anneaux de descripteurs, DMA.
 * Le noyau projette la memoire a l'identique : adresse virtuelle = adresse physique. */
#include "noyau.h"
#include "e1000.h"

#define NRX 32
#define NTX 16
struct rxd { uint64_t adr; uint16_t lg, somme; uint8_t etat, erreurs; uint16_t special; };
struct txd { uint64_t adr; uint16_t lg; uint8_t cso, cmd, etat, css; uint16_t special; };
static volatile struct rxd rx[NRX] __attribute__((aligned(16)));
static volatile struct txd tx[NTX] __attribute__((aligned(16)));
static uint8_t rxb[NRX][2048], txb[NTX][2048];
static volatile uint32_t *reg;
static unsigned rxi, txi;

#define R(o) reg[(o) / 4]

static uint32_t pci_lit(int dev, int off)
{
    outl(0xCF8, 0x80000000u | (uint32_t)dev << 11 | (uint32_t)off);
    return inl(0xCFC);
}
static void pci_ecrit(int dev, int off, uint32_t v)
{
    outl(0xCF8, 0x80000000u | (uint32_t)dev << 11 | (uint32_t)off);
    outl(0xCFC, v);
}

int e1000_init(uint8_t mac[6])
{
    int dev = 0;
    while (dev < 32 && pci_lit(dev, 0) != 0x100E8086u) dev++;       /* bus 0 */
    if (dev == 32) return -1;
    uint32_t bar = pci_lit(dev, 0x10) & ~15u;
    if (bar < 0xC0000000u) return -1;                               /* hors de la zone projetee */
    pci_ecrit(dev, 4, (pci_lit(dev, 4) & 0xFFFF) | 6);              /* memoire + maitre du bus */
    reg = (volatile uint32_t *)(uintptr_t)bar;

    R(0x00D8) = 0xFFFFFFFF;                  /* IMC */
    R(0x0000) |= 0x40;                       /* CTRL.SLU : lien */
    uint32_t bas = R(0x5400), haut = R(0x5404);
    for (int i = 0; i < 4; i++) mac[i] = (uint8_t)(bas >> (8 * i));
    mac[4] = (uint8_t)haut; mac[5] = (uint8_t)(haut >> 8);
    for (int i = 0; i < 128; i++) R(0x5200 + 4 * i) = 0;            /* table multidiffusion */

    for (int i = 0; i < NRX; i++) rx[i] = (struct rxd){ .adr = (uint64_t)rxb[i] };
    R(0x2800) = (uint32_t)(uint64_t)rx; R(0x2804) = 0; R(0x2808) = sizeof rx;
    R(0x2810) = 0; R(0x2818) = NRX - 1;
    R(0x0100) = 2u | 1u << 15 | 1u << 26;    /* RCTL : actif, diffusion, sans CRC */

    for (int i = 0; i < NTX; i++) tx[i] = (struct txd){ .adr = (uint64_t)txb[i], .etat = 1 };
    R(0x3800) = (uint32_t)(uint64_t)tx; R(0x3804) = 0; R(0x3808) = sizeof tx;
    R(0x3810) = 0; R(0x3818) = 0;
    R(0x0410) = 10 | 8 << 10 | 6 << 20;      /* TIPG */
    R(0x0400) = 2u | 8u | 0x10u << 4 | 0x40u << 12;                 /* TCTL */

    R(0x00D0) = 0x80 | 0x10 | 0x40;          /* IMS : reception, seuil, debordement */
    return (int)(pci_lit(dev, 0x3C) & 0xFF);
}
void e1000_acquitte(void) { (void)R(0x00C0); }

void e1000_emet(const uint8_t *t, size_t n)
{
    volatile struct txd *d = &tx[txi];
    for (int i = 0; i < 1000000 && !(d->etat & 1); i++) ;
    if (n > 2048 || !(d->etat & 1)) return;
    memcpy(txb[txi], t, n);
    d->lg = (uint16_t)n; d->etat = 0; d->cmd = 0x0B;                /* fin, CRC, compte rendu */
    txi = (txi + 1) % NTX;
    __asm__ volatile("" : : : "memory");
    R(0x3818) = txi;
}
int e1000_recoit(uint8_t *t, size_t max)
{
    volatile struct rxd *d = &rx[rxi];
    if (!(d->etat & 1)) return 0;
    int n = d->lg;
    if ((size_t)n > max || !(d->etat & 2)) n = 0; else memcpy(t, rxb[rxi], (size_t)n);
    d->etat = 0;
    R(0x2818) = rxi;
    rxi = (rxi + 1) % NRX;
    return n ? n : e1000_recoit(t, max);
}
