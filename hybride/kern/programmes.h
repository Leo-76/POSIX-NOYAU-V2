#ifndef PROGRAMMES_H
#define PROGRAMMES_H
#include <stddef.h>
#include <stdint.h>
/* programmes incorpores au noyau (table produite par le Makefile) */
struct programme { const char *nom; const uint8_t *debut, *fin; };
extern const struct programme programmes[];
const uint8_t *programme(const char *nom, size_t *taille);
#endif
