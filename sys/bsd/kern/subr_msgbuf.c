/* tampon des messages du noyau : un anneau ou kprintf recopie ce qu'il ecrit, relu par l'appel msgbuf */
#include "k.h"

#define TAMPON 8192
static char anneau[TAMPON];
static u64 ecrits, efface;      /* rang du prochain caractere, et du premier encore montre */

void msgbuf_ajoute(char c) { anneau[ecrits++ % TAMPON] = c; }

/* les derniers messages dans les n octets donnes ; rend leur longueur */
long msgbuf_copie(u64 adresse, u64 n)
{
    u64 debut = ecrits > TAMPON ? ecrits - TAMPON : 0;
    if (debut < efface) debut = efface;
    if (ecrits - debut > n) debut = ecrits - n;
    u64 total = ecrits - debut, fait = 0;
    while (fait < total) {
        u64 place = (debut + fait) % TAMPON, morceau = TAMPON - place;
        if (morceau > total - fait) morceau = total - fait;
        if (copyout(adresse + fait, anneau + place, morceau)) return -EFAULT;
        fait += morceau;
    }
    return total;
}

void msgbuf_efface(void) { efface = ecrits; }
