#ifndef ECRAN_H
#define ECRAN_H
#include "noyau.h"
void ecran_car(char c);
int  clavier_lit(void);                      /* -1 : rien */
extern int clavier_qwerty;                   /* option d'amorcage « qwerty » */
#endif
