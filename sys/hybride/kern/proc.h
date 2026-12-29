#ifndef PROC_H
#define PROC_H
#include "mem.h"
#include "fs.h"
#include "../import/bsd43/processus.h"
#include "../import/bsd43/ordonnanceur.h"
#define PILE_NOYAU (32 * 1024)

struct kproc {
    int vivant;                 /* ressources a rendre quand le processus meurt */
    int ordo;                   /* case dans l'ordonnanceur */
    struct espace *esp;
    uint8_t *pile;
    uint64_t ksp;
    char nom[16];
    char cwd[96];
    struct fdt fd;
    int sig_pere, pere;         /* prctl : signal a la mort de ce pere */
};
extern struct table table;
extern struct ordo ordo;
extern struct kproc procs[PMAX], *courant;
extern int pid_courant;

void proc_init(void);
int  proc_premier(const char *nom, const char *arg);

/* tty.c */
void tty_interruption(void);
_Noreturn void proc_oisif(void);
void commuter(void);
void dormir(const void *canal);
void reveiller(const void *canal);
int  proc_fork(struct cadre_trap *c);
int  proc_exec(struct cadre_trap *c, const char *nom, char *args, int argc, size_t lg);
_Noreturn void proc_quitte(int code);
int  proc_attend(int *code);
int  proc_tue(int pid, int sig);
void proc_retour_utilisateur(void);
void proc_horloge(void);
void proc_masque(unsigned masque);                    /* signaux bloques du processus courant */

/* syscall.c */
void syscall(struct cadre_trap *c);
#endif
