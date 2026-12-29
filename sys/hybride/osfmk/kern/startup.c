/* Entree du noyau : initialisation ordonnee (import/design/boot, facon SYSINIT). */
#include "noyau.h"
#include "proc.h"
#include "essais_k.h"
#include "ecran.h"
#include "compat.h"
#include "boot.h"

static char ligne_cmd[128];
static int essai;

static int i_console(void *a) { (void)a; console_init(); kprintf("\nNOYAU-ESSAI x86_64\n"); return 0; }
static int i_trap(void *a) { (void)a; trap_init(); kprintf("interruptions et horloge %d Hz pretes\n", HZ); return 0; }
static int i_memoire(void *a) { (void)a; mem_init(); kprintf("memoire : %d pages libres (buddy), tas noyau pret\n", pages_libres()); return 0; }
static int i_essais(void *a)
{
    if (!essai) return 0;
    i_essai_trap(a); i_essai_horloge(a); i_essai_memoire(a);
    return 0;
}
static int i_fs(void *a) { (void)a; prise_init(); fs_init(); compat_init(); return 0; }
static int i_net(void *a) { (void)a; net_init(); return 0; }
static int cadres_max;
static int i_proc(void *a) { (void)a; if (cadres_max) vm_limite(cadres_max); proc_init(); return proc_premier("init", essai ? "essai" : ""); }

void trap(struct cadre_trap *c)
{
    int utilisateur = c->cs & 3;
    if (c->num == 128) {
        syscall(c);
    } else if (c->num == 32) {
        tics++; callout_tick(&roue); net_horloge(); proc_horloge(); compat_horloge(); outb(0x20, 0x20);
    } else if (c->num >= 32 && c->num < 48) {
        if ((int)c->num - 32 == net_irq()) net_interruption();    /* ligne a niveau : avant l'acquittement */
        if (c->num >= 40) outb(0xA0, 0x20);
        outb(0x20, 0x20);
        if (c->num == 36 || c->num == 33) tty_interruption();
    } else if (c->num == 3 && !utilisateur) {
        kprintf("point d'arret a %p\n", (void *)c->rip);
    } else {
        uint64_t va = 0;
        if (c->num == 14) {
            __asm__ volatile("mov %%cr2,%0" : "=r"(va));
            struct espace *e = essai_esp ? essai_esp : courant ? courant->esp : NULL;
            if (!esp_faute(e, va, c->err & 2)) goto retour;
        }
        if (!utilisateur) panique("exception %lu, erreur %lx, rip %p, adresse %p", c->num, c->err, (void *)c->rip, (void *)va);
        kprintf("%s[%d] : exception %lu (rip %p, adresse %p), tue\n", courant->nom, pid_courant, c->num, (void *)c->rip, (void *)va);
        proc_quitte(128 + 11);
    }
retour:
    if (utilisateur) proc_retour_utilisateur();
}

static struct sysinit departs[] = {
    { 1, 0, i_console, 0 },
    { 2, 0, i_trap, 0 },
    { 3, 0, i_memoire, 0 },
    { 4, 0, i_essais, 0 },
    { 5, 0, i_fs, 0 },
    { 6, 0, i_net, 0 },
    { 8, 0, i_proc, 0 },
};

void kmain(uint32_t magie, const uint32_t *info)
{
    if (magie == 0x2BADB002 && info[0] & 4) strlcpy(ligne_cmd, (const char *)(uintptr_t)info[4], sizeof ligne_cmd);
    /* QEMU met le chemin du noyau en premier mot : les options sont les mots suivants */
    const char *cadres = NULL;                                   /* cadres=N : pages utilisateur en memoire */
    char *suite, *mot = strtok_r(ligne_cmd, " ", &suite);
    while (mot && (mot = strtok_r(NULL, " ", &suite))) {
        if (!strcmp(mot, "essai")) essai = 1;
        else if (!strcmp(mot, "ramdisque")) ata_interdit = 1;     /* ne touche a aucun disque */
        else if (!strcmp(mot, "qwerty")) clavier_qwerty = 1;
        else if (!strncmp(mot, "cadres=", 7)) cadres = mot;
    }
    if (cadres) cadres_max = atoi(cadres + 7);
    size_t n = sizeof departs / sizeof *departs;
    if (mi_startup(departs, n) != n) panique("initialisation interrompue");
    proc_oisif();
}
