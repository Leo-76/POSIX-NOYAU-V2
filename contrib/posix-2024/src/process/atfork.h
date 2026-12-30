#ifndef PX_ATFORK_H
#define PX_ATFORK_H

#define PX_ATFORK_MAX 64

struct px_atfork {
    void (*prepare)(void), (*parent)(void), (*child)(void);
};

extern struct px_atfork px_atfork_list[PX_ATFORK_MAX];
extern int px_atfork_count;

#endif
