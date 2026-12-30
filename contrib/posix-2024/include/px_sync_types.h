/* Synchronisation objects of the px_ library; distinct from the libc's types. */
#ifndef PX_SYNC_TYPES_H
#define PX_SYNC_TYPES_H

#include <stdatomic.h>

typedef struct { atomic_int state; int type, owner, count, pshared, ceiling; } px_pthread_mutex_t;
typedef struct { int type, pshared, protocol, ceiling, robust; } px_pthread_mutexattr_t;
typedef struct { atomic_uint seq; int clock; } px_pthread_cond_t;
typedef struct { int clock, pshared; } px_pthread_condattr_t;
typedef struct {
    px_pthread_mutex_t lock;
    px_pthread_cond_t readers, writers;
    int active, writer, waiting_writers;    /* writer holds the owner's thread id */
} px_pthread_rwlock_t;
typedef struct { int pshared; } px_pthread_rwlockattr_t;
typedef struct {
    px_pthread_mutex_t lock;
    px_pthread_cond_t changed;
    unsigned needed, arrived, leaving, generation;
} px_pthread_barrier_t;
typedef struct { int pshared; } px_pthread_barrierattr_t;
typedef atomic_int px_pthread_spinlock_t;
typedef atomic_int px_pthread_once_t;
typedef unsigned px_pthread_key_t;
typedef struct { atomic_uint value, waiters; } px_sem_t;

#define PX_PTHREAD_MUTEX_INITIALIZER {0}
#define PX_PTHREAD_COND_INITIALIZER {0}
#define PX_PTHREAD_RWLOCK_INITIALIZER {0}
#define PX_PTHREAD_ONCE_INIT 0

#endif
