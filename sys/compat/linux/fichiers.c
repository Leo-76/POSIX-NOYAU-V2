/* flock, copy_file_range */
#include "linux.h"

/* les verrous flock appartiennent au fichier ouvert (partage par dup et fork) ;
   ils sont sans rapport avec les verrous de fcntl */
#define NFLOCK 64
static struct { struct file *f; struct inode *ip; int exclusif; } verrous[NFLOCK];

void flock_oublie(struct file *f)
{
    for (int i = 0; i < NFLOCK; i++) if (verrous[i].f == f) verrous[i].f = NULL;
}

long sys_flock(int fd, int op)
{
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    int genre = op & ~LOCK_NB;
    if (!f->ip || (genre != LOCK_SH && genre != LOCK_EX && genre != LOCK_UN)) return -EINVAL;
    flock_oublie(f);                    /* un changement de genre relache d'abord */
    if (genre == LOCK_UN) return 0;
    for (;;) {
        int gene = 0, libre = -1;
        for (int i = 0; i < NFLOCK; i++) {
            if (!verrous[i].f) libre = i;
            else if (verrous[i].ip == f->ip && verrous[i].f != f && (verrous[i].exclusif || genre == LOCK_EX)) gene = 1;
        }
        if (!gene) {
            if (libre < 0) return -ENOLCK;
            verrous[libre].f = f; verrous[libre].ip = f->ip; verrous[libre].exclusif = genre == LOCK_EX;
            return 0;
        }
        if (op & LOCK_NB) return -EWOULDBLOCK;
        if (gl_patiente()) return -ERESTART;
    }
}

/* copie dans le noyau entre deux fichiers ordinaires ; upos nul : position courante */
long sys_copy_file_range(int de, u64 upos_de, int vers, u64 upos_vers, u64 n)
{
    struct file *a = fd_get(de), *b = fd_get(vers);
    if (!a || !b || (a->flags & O_ACCMODE) == O_WRONLY || (b->flags & O_ACCMODE) == O_RDONLY || (b->flags & O_APPEND)) return -EBADF;
    if (!a->ip || !b->ip || a->pipe || b->pipe || !S_ISREG(a->ip->mode) || !S_ISREG(b->ip->mode)) return -EINVAL;
    long i = (long)a->off, o = (long)b->off;
    if (upos_de && copyin(&i, upos_de, 8)) return -EFAULT;
    if (upos_vers && copyin(&o, upos_vers, 8)) return -EFAULT;
    if (i < 0 || o < 0) return -EINVAL;
    if ((u64)i >= a->ip->size) return 0;
    if (n > a->ip->size - i) n = a->ip->size - i;
    if (a->ip == b->ip && (u64)i < o + n && (u64)o < i + n) return -EINVAL;
    if (n && (u64)o >= cur->lim_fichier) { signal_envoie(cur, SIGXFSZ); return -EFBIG; }
    if (n > cur->lim_fichier - o) n = cur->lim_fichier - o;
    char *t = page_alloc();
    if (!t) return -ENOMEM;
    u64 fait = 0;
    long r = 0;
    while (fait < n) {
        long lu = inode_lit(a->ip, t, i + fait, n - fait < PAGE ? n - fait : PAGE);
        if (lu <= 0) break;
        r = inode_ecrit(b->ip, t, o + fait, lu);
        if (r <= 0) break;
        fait += r;
    }
    page_free(t);
    if (!fait) return r < 0 ? r : 0;
    droits_abaisse(b->ip);
    i += fait; o += fait;
    if (upos_de) { if (copyout(upos_de, &i, 8)) return -EFAULT; } else a->off = i;
    if (upos_vers) { if (copyout(upos_vers, &o, 8)) return -EFAULT; } else b->off = o;
    return (long)fait;
}
