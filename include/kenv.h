/* kenv(2) : l'environnement du noyau ; non compatible binaire avec FreeBSD */
#ifndef KENV_H
#define KENV_H
#define KENV_GET 0
#define KENV_SET 1
#define KENV_UNSET 2
#define KENV_DUMP 3
#define KENV_MNAMELEN 64
#define KENV_MVALLEN 64
#define KENV_MAX 32
/* GET rend la longueur avec le zero final ; DUMP les octets ecrits ; SET et UNSET 0 ; -1 et errno sinon */
int kenv(int action, const char *name, char *value, int len);
#endif
