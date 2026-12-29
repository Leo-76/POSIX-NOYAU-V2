/* eventfd : un compteur qu'on lit et qu'on ecrit */
#include "linux.h"

/* ---------- eventfd ---------- */
long sys_eventfd(uint64_t depart, int drapeaux)
{
    struct gnufd *g;
    long fd = gl_nouveau(GL_EVENTFD, drapeaux & ~EFD_SEMAPHORE, &g);
    if (fd < 0) return fd;
    g->u.ev.compte = (uint32_t)depart;
    g->u.ev.semaphore = drapeaux & EFD_SEMAPHORE;
    return fd;
}

