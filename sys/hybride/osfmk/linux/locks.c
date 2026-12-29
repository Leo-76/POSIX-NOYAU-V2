/* flock */
#include "linux.h"

/* les verrous flock appartiennent au fichier ouvert (partage par dup et fork) */
#define NFLOCK 32
static struct { struct fichier *f; struct vnode *v; int exclusif; } verrous[NFLOCK];

void flock_oublie(struct fichier *f)
{
    for (int i = 0; i < NFLOCK; i++) if (verrous[i].f == f) verrous[i].f = NULL;
}

long sys_flock(int fd, int op)
{
    struct fichier *f = fd_de(&courant->fd, fd);
    if (!f) return -EBADF;
    int genre = op & ~LOCK_NB;
    if (genre != LOCK_SH && genre != LOCK_EX && genre != LOCK_UN) return -EINVAL;
    flock_oublie(f);                    /* un changement de genre relache d'abord */
    if (genre == LOCK_UN) return 0;
    for (;;) {
        int gene = 0, libre = -1;
        for (int i = 0; i < NFLOCK; i++) {
            if (!verrous[i].f) libre = i;
            else if (verrous[i].v == f->v && verrous[i].f != f && (verrous[i].exclusif || genre == LOCK_EX)) gene = 1;
        }
        if (!gene) {
            if (libre < 0) return -ENOSPC;
            verrous[libre].f = f; verrous[libre].v = f->v; verrous[libre].exclusif = genre == LOCK_EX;
            return 0;
        }
        if (op & LOCK_NB) return -EAGAIN;
        patiente();
    }
}

