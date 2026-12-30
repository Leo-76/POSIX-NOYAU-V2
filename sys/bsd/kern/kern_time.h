/* durees en tics et recherche d'un processus : ce que partagent les appels de temps,
   de signaux et d'ordonnancement, et sys/kern/temps */
#ifndef KERN_TIME_H
#define KERN_TIME_H
#include "k.h"

#define NS_TIC (1000000000 / HZ)
static inline int delai_valide(const struct timespec *t) { return t->tv_sec >= 0 && t->tv_nsec >= 0 && t->tv_nsec < 1000000000; }
static inline u64 en_tics(const struct timespec *t) { return t->tv_sec * HZ + (t->tv_nsec + NS_TIC - 1) / NS_TIC; }
static inline struct timespec en_temps(u64 n) { struct timespec t = { n / HZ, (n % HZ) * NS_TIC }; return t; }
/* sys_sched.c : le processus de numero pid (0 : l'appelant) */
struct proc *cherche(u64 pid);
#endif
