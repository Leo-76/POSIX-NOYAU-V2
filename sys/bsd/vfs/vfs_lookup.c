/* les chemins donnes aux appels : copie depuis le programme et point de depart des appels *at */
#include "vfs.h"

int chemin(u64 u, char *k)
{
    int r = copyinstr(k, u, PATH_MAX);
    if (cur->at_n < 2) cur->at_chemin[cur->at_n++] = k;     /* pour les appels *at : voir resout */
    return r < 0 ? r : 0;
}

/* point de depart d'un chemin relatif : le repertoire ouvert en dfd (NULL : repertoire courant) */
long depart_de(u64 dfd, u64 uchemin, struct inode **base)
{
    char premier;
    *base = NULL;
    if ((int)dfd == AT_FDCWD) return 0;
    if (copyin(&premier, uchemin, 1)) return -EFAULT;
    if (premier == '/' || !premier) return 0;
    struct file *f = fd_get((int)dfd);
    if (!f) return -EBADF;
    if (!f->ip || !S_ISDIR(f->ip->mode)) return -ENOTDIR;
    if (!fs_sous_racine(f->ip)) return -EPERM;       /* ouvert avant un chroot */
    *base = f->ip;
    return 0;
}
