#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static int essais_faits, essais_rates;
#define VERIFIE(c) do { essais_faits++; if (!(c)) { essais_rates++; printf("ECHEC %s:%d : %s\n", __FILE__, __LINE__, #c); } } while (0)
static int bilan(const char *nom) { printf("%-14s %d/%d\n", nom, essais_faits - essais_rates, essais_faits); return essais_rates != 0; }
