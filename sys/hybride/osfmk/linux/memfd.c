/* memfd_create : un fichier en memoire sans nom */
#include "linux.h"

/* les fichiers sans nom sont ranges dans un dossier hors de l'arbre, jusqu'a leur derniere fermeture */
static struct vnode *anonymes;

long sys_memfd_create(uint64_t unom, int drapeaux)
{
    static unsigned numero;
    char nom[24], ignore[64];
    if (chaine_de(ignore, unom, sizeof ignore) < 0) return -EFAULT;   /* le nom ne sert pas */
    if (drapeaux) return -EINVAL;
    if (!anonymes && !(anonymes = v_racine())) return -ENOMEM;
    ksnprintf(nom, sizeof nom, "memfd%u", ++numero);
    struct vnode *v = v_cree(anonymes, nom, 0);
    if (!v) return -ENOMEM;
    int fd = fd_ouvre(&courant->fd, v, F_LECTURE | F_ECRITURE);
    if (fd < 0) { anonymes->ops->supprime(anonymes, nom); return -ENFILE; }
    return fd;
}

void memfd_oublie(struct vnode *v)
{
    if (!anonymes || v->ouvert) return;
    for (struct vnode *x = anonymes->fils; x; x = x->frere) if (x == v) {
        char nom[VNOM];
        strlcpy(nom, v->nom, sizeof nom);
        xattr_oublie(v);
        anonymes->ops->supprime(anonymes, nom);
        return;
    }
}

