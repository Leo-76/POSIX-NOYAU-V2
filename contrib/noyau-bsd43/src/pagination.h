/* Pagination a la demande avec horloge a deux aiguilles */
#ifndef PAGINATION_H
#define PAGINATION_H
#define TPAGE 1024
#define NPAGES 64            /* pages virtuelles par processus */
#define NESPACES 4
#define MAXCADRES 32
struct pte { short cadre; char present, ecart; };                /* ecart : une copie existe sur l'echange */
struct cadre { short esp, page; char pris, reference, modifie; };
struct vm {
    int ncadres, aiguille, ecartement;
    struct pte table[NESPACES][NPAGES];
    struct cadre c[MAXCADRES];
    unsigned char mem[MAXCADRES][TPAGE], echange[NESPACES][NPAGES][TPAGE];
    unsigned long fautes, ecritures;
};
void vm_init(struct vm *v, int ncadres, int ecartement);
int  vm_lit(struct vm *v, int esp, unsigned adr);                /* -1 : adresse invalide */
int  vm_ecrit(struct vm *v, int esp, unsigned adr, unsigned char x);
#endif
