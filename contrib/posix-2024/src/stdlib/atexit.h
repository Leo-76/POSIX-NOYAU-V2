#ifndef PX_ATEXIT_H
#define PX_ATEXIT_H

struct px_handlers {
    void (**fn)(void);
    size_t count, capacity;
};

int px_handlers_add(struct px_handlers *h, void (*fn)(void));
void px_handlers_run(struct px_handlers *h);

extern struct px_handlers px_exit_handlers, px_quick_handlers;

#endif
