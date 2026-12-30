#ifndef FORMAT_H
#define FORMAT_H
#include <stdarg.h>
/* printf reduit, commun au noyau et aux programmes : %s %c %d %u %x %p, largeur, '0', '-', l, z */
void formate(void (*met)(void *, char), void *ctx, const char *f, va_list ap);
#endif
