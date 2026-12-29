/* flock, copy_file_range */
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

/* fichier ordinaire : ni tube, ni socket, ni peripherique, ni dossier */
static int ordinaire(const struct fichier *f) { return !f->v->rep && !f->v->ops->pret && !f->v->ops->ferme; }

/* copie dans le noyau entre deux fichiers ordinaires ; upos nul : position courante */
long sys_copy_file_range(int de, uint64_t upos_de, int vers, uint64_t upos_vers, uint64_t n)
{
    struct fichier *a = fd_de(&courant->fd, de), *b = fd_de(&courant->fd, vers);
    if (!a || !b || !(a->mode & F_LECTURE) || !(b->mode & F_ECRITURE)) return -EBADF;
    if (!ordinaire(a) || !ordinaire(b) || !a->v->ops->lit || !b->v->ops->ecrit) return -EINVAL;
    long i = a->pos, o = b->pos;
    if (upos_de && copie_de(&i, upos_de, 8)) return -EFAULT;
    if (upos_vers && copie_de(&o, upos_vers, 8)) return -EFAULT;
    if (i < 0 || o < 0) return -EINVAL;
    if (i >= a->v->taille) return 0;
    if (n > (uint64_t)(a->v->taille - i)) n = (uint64_t)(a->v->taille - i);
    if (a->v == b->v && i < o + (long)n && o < i + (long)n) return -EINVAL;
    char *t = page_alloue();
    if (!t) return -ENOMEM;
    uint64_t fait = 0;
    long r = 0;
    while (fait < n) {
        long lu = a->v->ops->lit(a->v, i + (long)fait, t, n - fait < PAGE ? n - fait : PAGE);
        if (lu <= 0) break;
        r = b->v->ops->ecrit(b->v, o + (long)fait, t, (size_t)lu);
        if (r <= 0) break;
        fait += (uint64_t)r;
    }
    page_libere(t);
    if (!fait) return r < 0 ? -ENOSPC : 0;
    inotify_note(b->v, IN_MODIFY, "");
    i += (long)fait; o += (long)fait;
    if (upos_de) { if (copie_vers(upos_de, &i, 8)) return -EFAULT; } else a->pos = i;
    if (upos_vers) { if (copie_vers(upos_vers, &o, 8)) return -EFAULT; } else b->pos = o;
    return (long)fait;
}
