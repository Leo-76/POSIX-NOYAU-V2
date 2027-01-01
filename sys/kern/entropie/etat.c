/* sys/crypto/sha256.c est lie au noyau ; la structure est celle d'include/crypto.h */
#include "../../include/crypto.h"
#define SEUIL 64                /* evenements d'entree exiges avant de servir */
#define DISQUE_MAX 16           /* le disque, qu'un programme peut solliciter, compte peu */
static struct sha256 bassin;
static unsigned char reserve[SHA256_TAILLE];
static u32 nb_entrees, nb_disque, commence;

static u64 tsc(void)
{
    u32 bas, haut;
    __asm__ volatile("rdtsc" : "=a"(bas), "=d"(haut));
    return (u64)haut << 32 | bas;
}
