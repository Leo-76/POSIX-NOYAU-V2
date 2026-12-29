#include "mem.h"
extern struct espace *essai_esp;        /* espace actif pendant les essais de memoire */
int i_essai_trap(void *a);
int i_essai_horloge(void *a);
int i_essai_memoire(void *a);
