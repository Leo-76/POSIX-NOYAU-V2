/* Disque NVMe (PCI Express) : l'espace de noms 1 du premier controleur devient /dev/nvme (acces par
   octets). Une file de commandes, une commande a la fois, attente active. Secteurs de 512 octets
   seulement. */
#include "pilote.h"

#define SECTEUR 512
#define NVFILE 8                 /* entrees par file */
/* registres */
#define CAP   0x00
#define INTMS 0x0C
#define CC    0x14
#define CSTS  0x1C
#define AQA   0x24
#define ASQ   0x28
#define ACQ   0x30

struct soumission { u32 cdw0, nsid; u64 reserve, meta, prp1, prp2; u32 cdw10, cdw11, cdw12, cdw13, cdw14, cdw15; };
struct achevement { u32 resultat, reserve; u16 tete, file, cid, statut; };
struct file_nvme { struct soumission *sq; volatile struct achevement *cq; u32 queue, tete, phase, rang; };

static volatile u8 *reg;
static u64 secteurs;
static u32 pas;                             /* ecart entre deux sonnettes */
static u8 pages[5][PAGE] __attribute__((aligned(PAGE)));     /* files d'administration, d'e/s, tampon */
static struct file_nvme admin, es;

static u32 r(u32 o) { return *(volatile u32 *)(reg + o); }
static void w(u32 o, u32 v) { *(volatile u32 *)(reg + o) = v; }
static void w64(u32 o, u64 v) { w(o, (u32)v); w(o + 4, v >> 32); }
static int attend_pret(u32 voulu)
{
    for (int i = 0; i < 5000000; i++) {
        if ((r(CSTS) & 1) == voulu) return 0;
        inb(0x80);
    }
    return -EIO;
}

/* pose la commande dans la file et attend sa fin */
static int execute(struct file_nvme *f, struct soumission *s)
{
    f->sq[f->queue] = *s;
    f->queue = (f->queue + 1) % NVFILE;
    barriere();
    w(0x1000 + 2 * f->rang * pas, f->queue);
    volatile struct achevement *a = &f->cq[f->tete];
    for (int i = 0; (a->statut & 1) != f->phase; i++) {
        if (i == 5000000) return -EIO;
        inb(0x80);
    }
    barriere();
    u16 statut = a->statut >> 1;
    if (++f->tete == NVFILE) f->tete = 0, f->phase ^= 1;
    w(0x1000 + (2 * f->rang + 1) * pas, f->tete);
    return statut ? -EIO : 0;
}

/* n secteurs au plus 8, depuis ou vers un tampon contigu du noyau (deux pages au plus) */
static int envoie(u8 op, u64 lba, u32 n, const void *tampon)
{
    u64 a = (u64)tampon;
    struct soumission s = { .cdw0 = op, .nsid = 1, .prp1 = a,
                            .cdw10 = (u32)lba, .cdw11 = lba >> 32, .cdw12 = n ? n - 1 : 0 };
    if ((a & (PAGE - 1)) + n * SECTEUR > PAGE) s.prp2 = (a & ~(u64)(PAGE - 1)) + PAGE;
    return execute(&es, &s);
}

static void file_init(struct file_nvme *f, int rang, u8 *sq, u8 *cq)
{
    f->sq = (struct soumission *)sq; f->cq = (volatile struct achevement *)cq;
    f->queue = f->tete = 0; f->phase = 1; f->rang = rang;
}

static int choix(const struct pci *p) { return p->classe == 0x010802; }
static int sonde(void)
{
    struct pci p;
    if (pci_trouve(choix, &p)) return -ENODEV;
    pci_active(&p);
    u64 base = pci_lit(&p, 0x10) & ~0xFu;
    if ((pci_lit(&p, 0x10) & 6) == 4) base |= (u64)pci_lit(&p, 0x14) << 32;
    if (!(reg = mmio(base, 0x4000))) return -ENODEV;
    pas = 4u << (r(CAP + 4) & 15);

    w(CC, r(CC) & ~1u);                                     /* arret */
    if (attend_pret(0)) return -EIO;
    file_init(&admin, 0, pages[0], pages[1]);
    file_init(&es, 1, pages[2], pages[3]);
    w(INTMS, ~0u);
    w(AQA, (NVFILE - 1) << 16 | (NVFILE - 1));
    w64(ASQ, (u64)pages[0]);
    w64(ACQ, (u64)pages[1]);
    w(CC, 4u << 20 | 6u << 16 | 1u);                        /* entrees de 16 et 64 octets, pages de 4 Ko */
    if (attend_pret(1)) return -EIO;

    u8 *id = pages[4];
    struct soumission s = { .cdw0 = 0x06, .nsid = 1, .prp1 = (u64)id };         /* identifier l'espace 1 */
    if (execute(&admin, &s)) return -EIO;
    u64 taille = *(const u64 *)id;
    u32 format = *(const u32 *)(id + 128 + 4 * (id[26] & 15));
    if (!taille || (format >> 16 & 255) != 9) {
        kprintf("[noyau] disque NVMe ignore : secteurs d'une autre taille que 512 octets\n");
        return -ENODEV;
    }
    struct soumission cq = { .cdw0 = 0x05, .prp1 = (u64)pages[3], .cdw10 = (NVFILE - 1) << 16 | 1, .cdw11 = 1 };
    struct soumission sq = { .cdw0 = 0x01, .prp1 = (u64)pages[2], .cdw10 = (NVFILE - 1) << 16 | 1, .cdw11 = 1u << 16 | 1 };
    if (execute(&admin, &cq) || execute(&admin, &sq)) return -EIO;
    secteurs = taille;
    kprintf("[noyau] disque NVMe : %u Mo, /dev/nvme\n", secteurs / 2048);
    return 0;
}

/* copie entre le programme et le disque, a partir de la position du fichier */
static long transfert(struct file *f, u8 *u, u64 n, int ecriture)
{
    if (ecriture && bloc_sur_nvme() && fs_disque_monte()) return -EBUSY;    /* /disque est sur ce disque */
    u64 fin = secteurs * SECTEUR, fait = 0;
    u8 *page = pages[4];
    if (f->off >= fin) return ecriture && n ? -ENOSPC : 0;
    if (n > fin - f->off) n = fin - f->off;
    while (fait < n) {
        u64 lba = f->off / SECTEUR, dans = f->off % SECTEUR, k = PAGE - dans;
        if (k > n - fait) k = n - fait;
        u32 ns = (dans + k + SECTEUR - 1) / SECTEUR;
        /* un secteur entame doit etre lu avant d'etre recrit */
        if ((!ecriture || dans || (dans + k) % SECTEUR) && envoie(0x02, lba, ns, page)) break;
        if (ecriture) {
            memcpy(page + dans, u + fait, k);
            if (envoie(0x01, lba, ns, page)) break;
        } else memcpy(u + fait, page + dans, k);
        fait += k;
        f->off += k;
    }
    if (ecriture && fait && envoie(0x00, 0, 0, page)) return -EIO;          /* vide le cache du disque */
    return fait || !n ? (long)fait : -EIO;
}
/* pour sys/dev/ata.c (bloc_*) : transferts directs, sans le tampon de /dev/nvme */
u32 nvme_secteurs(void) { return secteurs > 0xFFFFFFFFu ? 0xFFFFFFFFu : (u32)secteurs; }
int nvme_lit(u32 lba, void *d, int n) { return envoie(0x02, lba, n, d); }
int nvme_ecrit(u32 lba, const void *s, int n) { return envoie(0x01, lba, n, s); }
void nvme_vide(void) { envoie(0x00, 0, 0, pages[4]); }
static long lit(struct file *f, u8 *u, u64 n) { return transfert(f, u, n, 0); }
static long ecrit(struct file *f, const u8 *u, u64 n) { return transfert(f, (u8 *)u, n, 1); }
const struct pilote pilote_nvme = { "/dev/nvme", 0600, sonde, lit, ecrit, NULL, 1 };
