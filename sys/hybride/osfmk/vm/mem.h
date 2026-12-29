#ifndef MEM_H
#define MEM_H
#include "noyau.h"
#define PAGE 4096
#define UBASE 0x40000000ull             /* espace utilisateur : PDPT[1] */
#define UFIN  0x80000000ull
#define UPILE_TAILLE (256 * 1024)

void mem_init(void);
void *page_alloue(void);                /* page physique a zero (adresse = adresse physique), ou NULL */
void page_libere(void *p);
int  pages_libres(void);

#define NREGIONS 8
#define PROJ_BAS  0x60000000ull          /* projections anonymes, entre le tas et la pile */
#define PROJ_HAUT 0x70000000ull
struct region { uint64_t debut, fin; int ecrit; };      /* debut nul : case libre */
struct espace { uint64_t *pml4; uint64_t tas0, tas; struct region regions[NREGIONS]; };
struct region *esp_region(struct espace *e, uint64_t va);
void esp_oublie_pages(struct espace *e, uint64_t va, uint64_t fin);          /* elles se reliront a zero */
int  esp_deplace(struct espace *e, uint64_t de, uint64_t vers, uint64_t n);  /* 0 ou -1, rien n'a bouge */
int  esp_presente(struct espace *e, uint64_t va);                            /* 0, 1, ou 3 si ecrivable */
extern unsigned long vm_fautes, vm_copies, vm_evictions, vm_retours;
void vm_limite(int cadres);             /* nombre de pages utilisateur gardees en memoire */
struct espace *esp_cree(void);
struct espace *esp_clone(struct espace *e);      /* fork : copie a l'ecriture */
void esp_detruit(struct espace *e);
void esp_active(struct espace *e);               /* NULL : espace du noyau seul */
void *esp_mappe(struct espace *e, uint64_t va, int ecrivable);   /* pour le chargeur */
int  esp_faute(struct espace *e, uint64_t va, int ecrit);        /* 0 : traitee */
int  esp_verifie(struct espace *e, uint64_t va, size_t n, int ecrit);

/* ata.c : disque IDE en PIO */
extern int ata_interdit;                 /* option « ramdisque » : aucun acces au disque */
int  ata_present(void);
int  ata_lit(uint32_t secteur, void *d, int n);
int  ata_ecrit(uint32_t secteur, const void *s, int n);
#define SECT_FS 0                        /* 4 Mio de systeme de fichiers */
#define SECT_ECHANGE 8192                /* puis l'echange */
#define NECHANGE 1024                    /* pages d'echange */
#endif
