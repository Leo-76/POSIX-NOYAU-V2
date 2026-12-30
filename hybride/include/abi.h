/* Appels systeme : int 0x80, numero dans rax, arguments dans rdi, rsi, rdx ; resultat dans rax. */
#ifndef ABI_H
#define ABI_H
enum {
    SYS_exit = 1, SYS_fork, SYS_exec, SYS_wait, SYS_getpid, SYS_read, SYS_write, SYS_sbrk, SYS_kill,
    SYS_dort, SYS_tics, SYS_eteint, SYS_nice, SYS_stats,
    SYS_open, SYS_close, SYS_dup2, SYS_pipe, SYS_mkdir, SYS_unlink, SYS_entree, SYS_stat, SYS_chdir, SYS_sync,
    SYS_prise, SYS_lie, SYS_ecoute, SYS_connecte, SYS_accepte, SYS_groupe, SYS_avant, SYS_ignore, SYS_proc, SYS_ping, SYS_tcp,
};
enum { O_LECT = 1, O_ECR = 2, O_CREE = 4, O_VIDE = 8, O_AJOUT = 16 };
struct stats_sys { unsigned long fautes, copies, evictions, retours, pages_libres, tics, disque_lus, disque_ecrits; };
struct proc_sys { int pid, pere, groupe, etat; unsigned long tics; char nom[16]; };
struct entree_sys { char nom[28]; int rep; long taille; };
#endif
