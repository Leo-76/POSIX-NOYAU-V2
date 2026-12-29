/* getrandom. Graine : compteur du processeur et heure ; melange xorshift64*.
   Ce n'est PAS un generateur sur pour des cles : il n'y a pas de reserve d'entropie. */
#include "linux.h"

long sys_getrandom(uint64_t u, uint64_t n)
{
    static uint64_t etat;
    uint32_t bas, haut;
    __asm__ volatile("rdtsc" : "=a"(bas), "=d"(haut));
    etat ^= ((uint64_t)haut << 32 | bas) + heure_boot_tics + tics;
    if (!etat) etat = 1;
    if (n > 4096) n = 4096;
    for (uint64_t i = 0; i < n; i += 8) {
        etat ^= etat >> 12; etat ^= etat << 25; etat ^= etat >> 27;
        uint64_t x = etat * 0x2545F4914F6CDD1Dull;
        if (copie_vers(u + i, &x, n - i < 8 ? n - i : 8)) return -EFAULT;
    }
    return (long)n;
}
