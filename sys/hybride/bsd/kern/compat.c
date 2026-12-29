/* La colle entre le noyau et les appels Linux et XNU : copies, sommeil, aiguillage et avis. */
#include "compat.h"
#include "linux.h"
#include "xnu.h"

int copie_de(void *d, uint64_t u, size_t n)
{
    if (n && esp_verifie(courant->esp, u, n, 0)) return -1;
    memcpy(d, (const void *)u, n);
    return 0;
}
int copie_vers(uint64_t u, const void *s, size_t n)
{
    if (n && esp_verifie(courant->esp, u, n, 1)) return -1;
    memcpy((void *)u, s, n);
    return 0;
}
int chaine_de(char *d, uint64_t u, size_t max)
{
    for (size_t i = 0; i < max; i++) {
        if (copie_de(d + i, u + i, 1)) return -1;
        if (!d[i]) return (int)i;
    }
    return -1;
}
static void sonne(void *canal) { reveiller(canal); }
void dort_jusqua(const void *canal, uint64_t fin)
{
    static struct callout m[PMAX];
    if (fin) callout_reset(&roue, &m[pid_courant], fin > tics ? fin - tics : 1, sonne, (void *)canal);
    dormir(canal);
    if (fin) callout_stop(&m[pid_courant]);
}
void patiente(void)
{
    static char canal[PMAX];
    dort_jusqua(&canal[pid_courant], tics + 1);
}

static void oubli(struct fichier *f) { linux_oubli(f); kqueue_oublie(f); }
void compat_init(void)
{
    fd_oubli = oubli;
    clock_init();
}
long compat_appel(struct cadre_trap *c)
{
    if (c->rax >= SYS_XNU) return xnu_appel(c);
    return linux_appel(c);
}
void compat_horloge(void) { host_horloge(); linux_horloge(); }
void compat_mort(int pid) { ipc_port_fin(pid); semaphore_fin(pid); }
void compat_cree(const char *chemin) { linux_cree(chemin); }
void compat_modifie(struct vnode *v) { inotify_note(v, IN_MODIFY, ""); }
void compat_supprime(const char *chemin, struct vnode *v) { linux_supprime(chemin, v); }
