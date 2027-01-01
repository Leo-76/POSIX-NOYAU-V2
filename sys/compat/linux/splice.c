/* splice : deplace des octets entre un tube et un fichier (ou un autre tube) sans passer par le programme.
   Positions courantes seulement ; au plus PIPE_BUF octets par appel. */
#include "linux.h"

long sys_splice(int de, int vers, u64 n)
{
    struct file *a = fd_get(de), *b = fd_get(vers);
    if (!a || !b || (a->flags & O_ACCMODE) == O_WRONLY || (b->flags & O_ACCMODE) == O_RDONLY) return -EBADF;
    if ((!a->pipe && !b->pipe) || a->pipe == b->pipe) return -EINVAL;
    if (!a->pipe && !(a->ip && S_ISREG(a->ip->mode))) return -EINVAL;
    if (!b->pipe && (!(b->ip && S_ISREG(b->ip->mode)) || (b->flags & O_APPEND))) return -EINVAL;
    if (n > PIPE_BUF) n = PIPE_BUF;
    if (!b->pipe) {                     /* la limite de taille se verifie avant de retirer du tube */
        if (n && b->off >= cur->lim_fichier) { signal_envoie(cur, SIGXFSZ); return -EFBIG; }
        if (n > cur->lim_fichier - b->off) n = cur->lim_fichier - b->off;
    }
    char *t = page_alloc();
    if (!t) return -ENOMEM;
    a->refs++; b->refs++;               /* un autre fil peut fermer pendant l'attente */
    long r;
    if (a->pipe) {
        r = pipe_lit(a, (u64)t, n);
        if (r > 0 && b->pipe) r = pipe_ecrit(b, (u64)t, r);
        else if (r > 0) {
            r = inode_ecrit(b->ip, t, b->off, r);
            if (r > 0) { b->off += r; droits_abaisse(b->ip); }
        }
    } else {
        r = a->off < a->ip->size ? inode_lit(a->ip, t, a->off, n < a->ip->size - a->off ? n : a->ip->size - a->off) : 0;
        if (r > 0) r = pipe_ecrit(b, (u64)t, r);
        if (r > 0) a->off += r;
    }
    file_lache(a); file_lache(b);
    page_free(t);
    return r;
}
