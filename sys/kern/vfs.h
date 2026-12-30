/* les appels sur les fichiers par leur chemin : ce que partagent vfs_lookup.c et vfs_syscalls.c */
#ifndef VFS_H
#define VFS_H
#include "k.h"

/* sys/kern/syscall/appel.c : l'aiguillage, que les appels *at rappellent */
long appel(struct cadre *c);
/* vfs_lookup.c */
int chemin(u64 u, char *k);
long depart_de(u64 dfd, u64 uchemin, struct inode **base);
#define CHEMIN(k, u) char k[PATH_MAX]; if ((r = chemin(u, k))) return r
#endif
