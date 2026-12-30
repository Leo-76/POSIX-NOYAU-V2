#ifndef PX_KEYS_H
#define PX_KEYS_H

#include <pthread.h>

#define PX_KEYS 1024

struct px_key {
    int used;
    unsigned generation;
    void (*destructor)(void *);
};

struct px_value {
    unsigned generation;
    void *value;
};

extern struct px_key px_keys[PX_KEYS];
extern pthread_mutex_t px_keys_lock;
extern _Thread_local struct px_value px_values[PX_KEYS];

/* Makes sure the destructors run when the calling thread ends. */
int px_keys_arm(void);

#endif
