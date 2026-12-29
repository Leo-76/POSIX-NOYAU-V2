/* SYSINIT-style startup: run initialisers sorted by subsystem, then order (ch. 15). */
#include <stddef.h>
struct sysinit { unsigned subsystem, order; int (*fn)(void *); void *arg; };
/* Returns the number run successfully; stops at the first failure. Sorts v. */
size_t mi_startup(struct sysinit *v, size_t n);
