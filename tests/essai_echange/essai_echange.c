/* Essai de l'echange : plus de memoire qu'il n'en reste, relue page par page, puis partagee par fork.
   Demande un disque avec une zone d'echange. */
#include "libc.h"
#include <sys/mman.h>
#include <sys/sysctl.h>
#include <sys/wait.h>

#define TAILLE_PAGE 4096UL
static unsigned long valeur(const char *nom)
{
    unsigned long v = 0;                /* sysctlbyname rend un nombre en binaire */
    size_t n = sizeof v;
    return sysctlbyname(nom, &v, &n, NULL, 0) ? 0 : v;
}
static unsigned long motif(unsigned long i) { return i * 0x9E3779B97F4A7C15UL + 1; }
static void remplit(char *p, unsigned long n)
{
    for (unsigned long i = 0; i < n; i++) *(unsigned long *)(p + i * TAILLE_PAGE) = *(unsigned long *)(p + i * TAILLE_PAGE + 4088) = motif(i);
}
static int intact(const char *p, unsigned long n)
{
    for (unsigned long i = 0; i < n; i++)
        if (*(const unsigned long *)(p + i * TAILLE_PAGE) != motif(i) || *(const unsigned long *)(p + i * TAILLE_PAGE + 4088) != motif(i)) return 0;
    return 1;
}
static char *reserve(unsigned long n)
{
    void *p = mmap(NULL, n * TAILLE_PAGE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return p == MAP_FAILED ? NULL : p;
}
static int verifie(const char *nom, int ok) { printf("%s %s\n", ok ? "OK   " : "ECHEC", nom); fflush(stdout); return !ok; }

int main(void)
{
    int e = 0;
    unsigned long sorties = valeur("vm.swapouts"), libres = valeur("vm.page_free_count");
    e += verifie("une zone d'echange existe", valeur("vm.swap_pages") > 8000);

    unsigned long n = libres + 6000;                /* 23 Mo de plus que la memoire libre */
    char *p = reserve(n);
    e += verifie("reserver plus que la memoire libre", p != NULL);
    if (p) {
        remplit(p, n);
        e += verifie("des pages sont parties sur le disque", valeur("vm.swapouts") > sorties);
        e += verifie("chaque page revient intacte", intact(p, n));
        /* le noyau lit et ecrit dans des pages echangees */
        int t[2];
        char lu[8];
        int ok = !pipe(t) && write(t[1], p, 8) == 8 && read(t[0], lu, 8) == 8 && !memcmp(lu, p, 8)
                 && write(t[1], lu, 8) == 8 && read(t[0], p + TAILLE_PAGE * 100 + 16, 8) == 8;
        e += verifie("appels systeme sur ces pages", ok && !memcmp(p + TAILLE_PAGE * 100 + 16, lu, 8) && intact(p, n));
        munmap(p, n * TAILLE_PAGE);
    }
    n = libres / 2 + 3000;                          /* pere et fils ensemble depassent la memoire */
    p = reserve(n);
    if (p) {
        remplit(p, n);
        fflush(stdout);
        pid_t f = fork();
        if (!f) _exit(intact(p, n) ? 0 : 1);
        int s = -1;
        if (f > 0) waitpid(f, &s, 0);
        e += verifie("le fils d'un fork relit tout", f > 0 && WIFEXITED(s) && !WEXITSTATUS(s));
        e += verifie("le pere aussi", intact(p, n));
        munmap(p, n * TAILLE_PAGE);
    } else e += verifie("seconde reservation", 0);
    /* restent les pages des autres programmes, sorties elles aussi */
    e += verifie("les cases des grandes reservations sont rendues", valeur("vm.swap_pages") - valeur("vm.swap_free_pages") < 1000);
    printf("essai_echange : %s\n", e ? "echec" : "reussi");
    fflush(stdout);
    return e != 0;
}
