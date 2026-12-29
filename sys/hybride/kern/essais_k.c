/* Essais internes du noyau (option "essai" de la ligne de commande). */
#include "noyau.h"
#include "essais_k.h"

static void sonne(void *a) { *(volatile int *)a = 1; }
int i_essai_horloge(void *a)
{
    (void)a;
    static struct callout c;
    static volatile int fini;
    uint64_t debut = tics;
    callout_reset(&roue, &c, 20, sonne, (void *)&fini);
    while (!fini) __asm__ volatile("sti; hlt; cli");
    kprintf("ESSAI horloge : minuterie de 20 tics echue apres %lu tics\n", tics - debut);
    kprintf("ESSAI horloge %s\n", tics - debut == 20 ? "OK" : "ECHEC");
    return 0;
}
int i_essai_trap(void *a)
{
    (void)a;
    __asm__ volatile("int3");
    kprintf("ESSAI exception OK\n");
    return 0;
}

struct espace *essai_esp;

#define VERIF(nom, c) kprintf("ESSAI %s %s\n", nom, (c) ? "OK" : "ECHEC")
int i_essai_memoire(void *a)
{
    (void)a;
    int avant = pages_libres();
    void *p = page_alloue(), *q = page_alloue();
    VERIF("buddy", p && q && p != q && pages_libres() == avant - 2);
    page_libere(p); page_libere(q);
    char *m = malloc(100), *g = malloc(20000);
    int ok = m && g && m != g;
    if (ok) { strlcpy(m, "tas", 100); m = realloc(m, 5000); ok = m && !strcmp(m, "tas"); }
    free(m); free(g);
    VERIF("tas", ok && pages_libres() == avant);

    struct espace *e = esp_cree();
    e->tas0 = UBASE; e->tas = UBASE + 512 * PAGE;
    essai_esp = e;
    esp_active(e);
    volatile uint64_t *v = (volatile uint64_t *)UBASE;
    unsigned long f = vm_fautes;
    v[0] = 123; v[512] = 456;
    VERIF("demande", v[0] == 123 && v[512] == 456 && vm_fautes == f + 2);

    struct espace *fils = esp_clone(e);
    v[0] = 999;                                   /* le pere ecrit : copie */
    essai_esp = fils; esp_active(fils);
    int vu = v[0] == 123 && v[512] == 456;
    essai_esp = e; esp_active(e);
    VERIF("copie-ecriture", vu && v[0] == 999 && vm_copies >= 1);
    esp_detruit(fils);

    if (ata_present()) {
        vm_limite(48);
        for (int i = 0; i < 300; i++) v[i * 512] = i * 7 + 1;
        ok = 1;
        for (int i = 0; i < 300; i++) ok &= v[i * 512] == (uint64_t)i * 7 + 1;
        kprintf("echange : %lu evictions, %lu retours\n", vm_evictions, vm_retours);
        VERIF("echange", ok && vm_evictions > 200 && vm_retours > 200);
        vm_limite(32768);
    }
    essai_esp = 0;
    esp_detruit(e);
    VERIF("liberation", pages_libres() == avant);
    return 0;
}
