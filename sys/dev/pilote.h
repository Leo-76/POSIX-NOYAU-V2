/* Pilotes simples : un fichier de /dev par pilote, sans interruption (attente active ou sommeil court).
   Numeros de peripheriques a partir de RDEV_PILOTE ; les terminaux et /dev/null gardent les leurs. */
#ifndef PILOTE_H
#define PILOTE_H
#include "k.h"

#define RDEV_PILOTE 64

struct pilote {
    const char *chemin;
    u32 mode;
    int (*sonde)(void);                                   /* 0 si le materiel est la */
    long (*lit)(struct file *, u8 *, u64);
    long (*ecrit)(struct file *, const u8 *, u64);
    long (*ioctl)(int, u64);
    int positionnable;                                    /* lseek permis */
};
extern const struct pilote pilote_pci, pilote_clavier, pilote_sata, pilote_reseau, pilote_son, pilote_usb, pilote_souris, pilote_disque,
    pilote_serie, pilote_lp, pilote_nvme;

void usb_minuteur(void);                    /* a chaque tic d'horloge */
void clavier_code(u8);                      /* un code de clavier PS/2 (dev/tty) */

/* la carte reseau (dev/reseau.c) et la pile IP (netinet) */
void reseau_releve(void);
int reseau_envoie(const u8 *, u32);
void reseau_mac(u8 *);
/* dev/rtl8168.c : l'autre carte possible */
int rtl8168_sonde(u8 *mac);
u32 rtl8168_recoit(u8 *trame);
int rtl8168_envoie(const u8 *, u32);
void net_recoit(const u8 *, u32);
long net_ioctl(int, u64);
void net_minuteur(void);                    /* a chaque tic d'horloge */

/* appels du reste du noyau */
void pilotes_init(void);
long pilote_lit(struct file *, u64, u64);
long pilote_ecrit(struct file *, u64, u64);
long pilote_ioctl(u32 rdev, int, u64);
int pilote_positionnable(u32 rdev);

/* table de clavier chargee par /dev/clavier (normal, majuscule, AltGr) ; NULL : celles du noyau */
#define CLAVIER_TOUCHES 0x59
extern const u8 *clavier_charge;

/* PCI (dev/pci.c) */
struct pci { u8 bus, dev, fn; u16 vendeur, produit; u32 classe; };
u32 pci_lit(const struct pci *, int registre);
void pci_ecrit(const struct pci *, int registre, u32);
int pci_trouve(int (*choix)(const struct pci *), struct pci *);
void pci_active(const struct pci *);                      /* entrees-sorties, memoire et DMA */
/* projette une zone de registres sans cache ; NULL si impossible */
volatile u8 *mmio(u64 physique, u64 taille);

static inline void outl(u16 p, u32 v) { __asm__ volatile("outl %0,%1" :: "a"(v), "Nd"(p)); }
static inline u32 inl(u16 p) { u32 v; __asm__ volatile("inl %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static inline u16 inw_p(u16 p) { u16 v; __asm__ volatile("inw %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static inline void barriere(void) { __asm__ volatile("mfence" ::: "memory"); }
#endif
