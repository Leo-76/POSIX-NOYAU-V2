#ifndef PX_NAMED_H
#define PX_NAMED_H

#include <pthread.h>
#include <sys/types.h>
#include "px_sync_types.h"

#define PX_SEM_PATH 272
#define SEM_FAILED_PX ((px_sem_t *)0)

/* Semaphores this process has open. */
struct px_named {
    px_sem_t *sem;
    dev_t device;
    ino_t inode;
    int uses;
    struct px_named *next;
};

extern struct px_named *px_named_list;
extern pthread_mutex_t px_named_lock;

int px_sem_path(const char *name, char path[PX_SEM_PATH]);

#endif
