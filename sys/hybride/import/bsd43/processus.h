/* Cycle de vie, signaux, groupes de processus et sessions */
#ifndef PROCESSUS_H
#define PROCESSUS_H
#define PMAX 32
#define SIG(n) (1u << (n))
enum { SINT = 2, SKILL = 9, STERM = 15, SCHLD = 17, SCONT = 18, SSTOP = 19, STTIN = 21, NSIG_ = 32 };
enum { E_LIBRE, E_VIF, E_ARRETE, E_ZOMBIE };
struct processus { int etat, parent, groupe, session, code; unsigned attente, masque, ignores, attrapes; };
struct table { struct processus p[PMAX]; int avant_plan; };       /* groupe qui possede le terminal */
void pr_init(struct table *t);                                     /* cree init, numero 1 */
int  pr_fork(struct table *t, int pid);
int  pr_exec(struct table *t, int pid);                            /* les signaux attrapes reviennent au defaut */
void pr_exit(struct table *t, int pid, int code);
int  pr_wait(struct table *t, int pid, int *code);                 /* -1 : aucun fils ; 0 : aucun fini */
int  pr_kill(struct table *t, int pid, int sig);                   /* pid < 0 : tout le groupe -pid */
int  pr_livre(struct table *t, int pid);                           /* signal remis a un gestionnaire, ou 0 */
int  pr_setpgid(struct table *t, int pid, int groupe);
int  pr_setsid(struct table *t, int pid);
int  pr_lit_terminal(struct table *t, int pid);                    /* -1 : arrete par SIGTTIN */
#endif
