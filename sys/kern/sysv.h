/* IPC System V : ce que partagent sysv_ipc.c, sysv_msg.c, sysv_sem.c et sysv_shm.c */
#ifndef SYSV_H
#define SYSV_H
#include "k.h"

#define NIPC 32                 /* objets de chaque genre */

struct objet { int pris; struct ipc_perm perm; };

/* sysv_ipc.c */
int ipc_ident(const struct ipc_perm *p, int i);
void *ipc_trouve(void *base, u64 pas, int id);
void ipc_libere(struct objet *o);
int ipc_acces(const struct ipc_perm *p, int voulu);
int ipc_maitre(const struct ipc_perm *p);
long ipc_obtient(void *base, u64 pas, key_t cle, int drapeaux, int *cree);
int ipc_change_perm(struct ipc_perm *p, const struct ipc_perm *n);

/* sysv_msg.c */
long sys_msgget(key_t cle, int drapeaux), sys_msgctl(int id, int cmd, u64 u);
long sys_msgsnd(int id, u64 u, u64 n, int drapeaux), sys_msgrcv(int id, u64 u, u64 n, long voulu, int drapeaux);
/* sysv_sem.c */
long sys_semget(key_t cle, u64 nsems, int drapeaux), sys_semop(int id, u64 u, u64 nops), sys_semctl(int id, int num, int cmd, u64 arg);
/* sysv_shm.c */
long sys_shmget(key_t cle, u64 taille, int drapeaux), sys_shmat(int id, u64 adr, int drapeaux);
long sys_shmctl(int id, int cmd, u64 u), sys_shmdt(u64 adr);
#endif
