/* <sys/ipc.h>; every function is prefixed with px_. */
#ifndef PX_IPC_H
#define PX_IPC_H

#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/types.h>

key_t px_ftok(const char *path, int id);
int px_msgctl(int id, int cmd, struct msqid_ds *buf);
int px_msgget(key_t key, int flags);
ssize_t px_msgrcv(int id, void *msg, size_t size, long type, int flags);
int px_msgsnd(int id, const void *msg, size_t size, int flags);
int px_semctl(int id, int num, int cmd, ...);
int px_semget(key_t key, int count, int flags);
int px_semop(int id, struct sembuf *ops, size_t count);
void *px_shmat(int id, const void *addr, int flags);
int px_shmctl(int id, int cmd, struct shmid_ds *buf);
int px_shmdt(const void *addr);
int px_shmget(key_t key, size_t size, int flags);

#endif
