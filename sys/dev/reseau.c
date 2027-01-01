/* Carte reseau Intel 82540EM (e1000), ou a defaut RTL8168 (dev/rtl8168.c) : /dev/reseau echange des trames Ethernet entieres.
   read rend une trame, ou 0 s'il n'y en a pas ; write en envoie une. ioctl RESEAU_MAC : l'adresse. */
#include "pilote.h"
#include "reseau_dev.h"

#define NRX 16
#define NTX 8
#define TAMPON 2048

struct desc_rx { u64 adr; u16 longueur, somme; u8 etat, erreurs; u16 special; };
struct desc_tx { u64 adr; u16 longueur; u8 cso, cmd, etat, css; u16 special; };
static volatile struct desc_rx rx[NRX] __attribute__((aligned(16)));
static volatile struct desc_tx tx[NTX] __attribute__((aligned(16)));
static u8 tampons_rx[NRX][TAMPON], tampons_tx[NTX][TAMPON];
static volatile u8 *reg;
static u32 prochain_rx, prochain_tx;
static u8 mac[6];
static int rtl;                  /* la carte est une RTL8168 */

static u32 r(int o) { return *(volatile u32 *)(reg + o); }
static void w(int o, u32 v) { *(volatile u32 *)(reg + o) = v; }

static int choix(const struct pci *p) { return p->vendeur == 0x8086 && p->produit == 0x100E; }
static int sonde(void)
{
    struct pci p;
    if (pci_trouve(choix, &p)) {
        if (rtl8168_sonde(mac)) return -ENODEV;
        rtl = 1;
        return 0;
    }
    pci_active(&p);
    if (!(reg = mmio(pci_lit(&p, 0x10) & ~0xFu, 0x20000))) return -ENODEV;
    w(0x00D8, ~0u);                                       /* aucune interruption */
    w(0x0000, r(0x0000) | 0x40);                          /* lien actif */
    for (int i = 0; i < 128; i++) w(0x5200 + 4 * i, 0);   /* table multicast vide */
    u32 bas = r(0x5400), haut = r(0x5404);
    for (int i = 0; i < 4; i++) mac[i] = bas >> (8 * i);
    mac[4] = haut; mac[5] = haut >> 8;
    for (int i = 0; i < NRX; i++) rx[i].adr = (u64)tampons_rx[i];
    w(0x2800, (u32)(u64)rx); w(0x2804, 0); w(0x2808, sizeof rx); w(0x2810, 0); w(0x2818, NRX - 1);
    w(0x0100, 1u << 1 | 1u << 15 | 1u << 26);             /* reception, diffusion, CRC retire */
    for (int i = 0; i < NTX; i++) tx[i].adr = (u64)tampons_tx[i], tx[i].etat = 1;
    w(0x3800, (u32)(u64)tx); w(0x3804, 0); w(0x3808, sizeof tx); w(0x3810, 0); w(0x3818, 0);
    w(0x0410, 10 | 8 << 10 | 6 << 20);
    w(0x0400, 1u << 1 | 1u << 3 | 0x10 << 4 | 0x40 << 12);
    return 0;
}

/* Les trames relevees vont a la pile IP du noyau et, en copie, dans une file pour /dev/reseau. */
#define NFILE 16
static u8 file_trames[NFILE][TRAME_MAX];
static u16 file_longueurs[NFILE];
static u32 file_tete, file_nb;

/* une trame relevee : a la file de /dev/reseau et a la pile IP */
static void livre(const u8 *trame, u32 l)
{
    if (file_nb == NFILE) file_tete = (file_tete + 1) % NFILE, file_nb--;   /* pleine : la plus ancienne part */
    {
        u32 i = (file_tete + file_nb++) % NFILE;
        memcpy(file_trames[i], trame, l);
        file_longueurs[i] = l;
    }
    net_recoit(trame, l);
}

void reseau_releve(void)
{
    if (rtl) {
        static u8 trame[TRAME_MAX];
        static int dedans;                            /* net_recoit peut envoyer, donc revenir ici */
        u32 l;
        if (dedans) return;
        dedans = 1;
        for (int k = 0; k < 16 && (l = rtl8168_recoit(trame)); k++) livre(trame, l);
        dedans = 0;
        return;
    }
    if (!reg) return;
    for (int k = 0; k < NRX; k++) {
        volatile struct desc_rx *d = &rx[prochain_rx];
        if (!(d->etat & 1)) return;
        barriere();
        u32 l = d->longueur;
        if (l > TRAME_MAX) l = TRAME_MAX;
        livre(tampons_rx[prochain_rx], l);
        d->etat = 0;
        w(0x2818, prochain_rx);
        prochain_rx = (prochain_rx + 1) % NRX;
    }
}
static long lit(struct file *f, u8 *u, u64 n)
{
    reseau_releve();
    if (!file_nb) return 0;
    u64 l = file_longueurs[file_tete];
    if (l > n) l = n;                                     /* le reste de la trame est perdu */
    memcpy(u, file_trames[file_tete], l);
    file_tete = (file_tete + 1) % NFILE;
    file_nb--;
    return (long)l;
}
int reseau_envoie(const u8 *u, u32 n)
{
    if ((!reg && !rtl) || n < 14 || n > TRAME_MAX) return -EINVAL;
    if (rtl) return rtl8168_envoie(u, n);
    volatile struct desc_tx *d = &tx[prochain_tx];
    if (!(d->etat & 1)) return -EAGAIN;
    memcpy(tampons_tx[prochain_tx], u, n);
    d->longueur = n; d->etat = 0; d->cmd = 1 | 2 | 8;     /* fin de trame, CRC, compte rendu */
    barriere();
    prochain_tx = (prochain_tx + 1) % NTX;
    w(0x3818, prochain_tx);
    for (int i = 0; i < 100000 && !(d->etat & 1); i++) inb(0x80);
    return d->etat & 1 ? (int)n : -EIO;
}
void reseau_mac(u8 *m) { memcpy(m, mac, sizeof mac); }
static long ecrit(struct file *f, const u8 *u, u64 n) { return reseau_envoie(u, n > TRAME_MAX ? TRAME_MAX + 1 : n); }
static long ioctl(int req, u64 arg)
{
    if (req == RESEAU_LIT_IP || req == RESEAU_POSE_IP) return reg || rtl ? net_ioctl(req, arg) : -ENODEV;
    return req == RESEAU_MAC ? copyout(arg, mac, sizeof mac) : -EINVAL;
}
const struct pilote pilote_reseau = { "/dev/reseau", 0600, sonde, lit, ecrit, ioctl, 0 };
