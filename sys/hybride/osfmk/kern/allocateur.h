/* Allocateur du noyau par puissances de deux (idee de McKusick et Karels) : free() sans la taille */
#ifndef ALLOCATEUR_H
#define ALLOCATEUR_H
#include <stddef.h>
#define APAGE 4096
#define ANPAGES 768             /* NOYAU-ESSAI : 3 Mio (64 pages a l origine) */
struct alloc {
    _Alignas(16) unsigned char zone[ANPAGES * APAGE];
    short classe[ANPAGES], suite[ANPAGES];     /* par page : taille des morceaux, ou nombre de pages */
    void *libres[13];
};
void a_init(struct alloc *a);
void *a_alloue(struct alloc *a, size_t n);
int a_libere(struct alloc *a, void *p);        /* -1 : pointeur refuse */
size_t a_taille(struct alloc *a, const void *p);   /* NOYAU-ESSAI : pour realloc */
#endif
