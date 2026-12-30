#ifndef PX_SIGNAMES_H
#define PX_SIGNAMES_H

struct px_signame {
    int number;
    const char *name;
};

extern const struct px_signame px_signames[];

#endif
