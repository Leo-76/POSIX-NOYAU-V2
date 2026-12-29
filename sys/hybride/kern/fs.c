/* Systeme de fichiers :
 *   vnodes et descripteurs : import/bsd43/vnode ; format sur disque : import/bsd43/ffs ;
 *   tampons : import/bsd43/cache (ecriture differee, vidage dans l'ordre C-LOOK) ; pilote : ata.c.
 * La racine est le ffs ; /tmp et /dev sont des systemes en memoire montes dessus. */
#include "fs.h"
#include "mem.h"
#include "programmes.h"
#include "../import/bsd43/cache.h"
#include "../import/bsd43/ffs.h"

#define NBLOCS (NGROUPES * BGROUPE)      /* 4096 blocs de 1 Kio */
#define FICHIER_MAX (256 * 1024)
static struct cache cache;
static struct ffs ffs;
static uint8_t *ram;                     /* disque en memoire s'il n'y a pas de disque IDE */
static uint8_t ramdisque[NBLOCS * TBLOC];
static struct vnode vn[NGROUPES * NINODES];
static struct vnode *racine;

void disque_lit_bloc(int b, void *d)
{
    if (ram) memcpy(d, ram + (size_t)b * TBLOC, TBLOC);
    else if (ata_lit(SECT_FS + b * 2, d, 2)) panique("lecture du bloc %d", b);
}
void disque_ecrit_bloc(int b, const void *s)
{
    if (ram) memcpy(ram + (size_t)b * TBLOC, s, TBLOC);
    else if (ata_ecrit(SECT_FS + b * 2, s, 2)) panique("ecriture du bloc %d", b);
}
void fs_sync(void) { cache_sync(&cache); }
void fs_stats(unsigned long *lus, unsigned long *ecrits) { *lus = cache.lectures; *ecrits = cache.ecritures; }

static const struct vops ffs_ops;
static struct vnode *vnode_de(int ino, const char *nom)
{
    struct inode i;
    if (ino < 0 || ffs_inode(&ffs, ino, &i)) return NULL;
    struct vnode *v = &vn[ino];
    v->ops = &ffs_ops; v->ino = ino; v->rep = i.type == F_REPERTOIRE; v->taille = i.taille;
    strlcpy(v->nom, nom, sizeof v->nom);
    return v;
}
static long f_lit(struct vnode *v, long pos, void *p, size_t n)
{
    if (v->rep || pos > FICHIER_MAX) return -1;
    return ffs_lit_a(&ffs, v->ino, (int)pos, p, n > FICHIER_MAX ? FICHIER_MAX : (int)n);
}
/* ffs_ecrit remplace tout le contenu : on relit, on modifie, on reecrit */
static long f_ecrit(struct vnode *v, long pos, const void *p, size_t n)
{
    struct inode i;
    if (v->rep || ffs_inode(&ffs, v->ino, &i) || pos < 0 || pos > FICHIER_MAX || n > (size_t)(FICHIER_MAX - pos)) return -1;
    size_t fin = (size_t)pos + n > (size_t)i.taille ? (size_t)pos + n : (size_t)i.taille;
    uint8_t *t = calloc(1, fin ? fin : 1);
    if (!t) return -1;
    ffs_lit(&ffs, v->ino, t, i.taille);
    memcpy(t + pos, p, n);
    int r = ffs_ecrit(&ffs, v->ino, t, (int)fin);
    free(t);
    if (r < 0) return -1;
    v->taille = (long)fin;
    return (long)n;
}
static struct vnode *f_cherche(struct vnode *r, const char *nom)
{
    int ino = ffs_cherche(&ffs, r->ino, nom);
    if (ino < 0) return NULL;
    return vnode_de(ino, nom);
}
static struct vnode *f_cree(struct vnode *r, const char *nom, int est_rep)
{
    int ino = ffs_cree(&ffs, r->ino, nom, est_rep ? F_REPERTOIRE : F_FICHIER);
    if (ino < 0) return NULL;
    vn[ino].monte = NULL; vn[ino].ouvert = 0;
    return vnode_de(ino, nom);
}
static int f_supprime(struct vnode *r, const char *nom)
{
    int ino = ffs_cherche(&ffs, r->ino, nom);
    if (ino < 0 || vn[ino].ouvert || vn[ino].monte) return -1;
    return ffs_supprime(&ffs, r->ino, nom);
}
static int f_entree(struct vnode *r, int rang, char *nom, int *est_rep, long *taille)
{
    int ino = ffs_entree(&ffs, r->ino, rang, nom);
    struct inode i;
    if (ino < 0 || ffs_inode(&ffs, ino, &i)) return -1;
    *est_rep = i.type == F_REPERTOIRE; *taille = i.taille;
    return 0;
}
static const struct vops ffs_ops = { f_lit, f_ecrit, f_cherche, f_cree, f_supprime, f_entree, 0, 0, 0 };

int fs_chemin(const char *cwd, const char *chemin, char *d, size_t max)
{
    size_t n = 0;
    const char *parties[2] = { chemin[0] == '/' ? "" : cwd, chemin };
    for (int k = 0; k < 2; k++)
        for (const char *c = parties[k]; *c;) {
            while (*c == '/') c++;
            size_t l = strcspn(c, "/");
            if (!l) break;
            if (l == 2 && c[0] == '.' && c[1] == '.') { while (n && d[--n] != '/') ; }
            else if (!(l == 1 && c[0] == '.')) {
                if (n + l + 2 > max) return -1;
                d[n++] = '/'; memcpy(d + n, c, l); n += l;
            }
            c += l;
        }
    if (!n) d[n++] = '/';
    d[n] = 0;
    return 0;
}
struct vnode *fs_vnode(const char *chemin) { return v_resout(racine, chemin); }
/* repertoire parent et dernier nom d'un chemin normalise */
static struct vnode *parent(const char *chemin, const char **nom)
{
    char t[128];
    const char *s = strrchr(chemin, '/');
    if (!s || !s[1] || (size_t)(s - chemin) >= sizeof t) return NULL;
    memcpy(t, chemin, (size_t)(s - chemin)); t[s - chemin] = 0;
    *nom = s + 1;
    struct vnode *v = v_resout(racine, t);
    return v && v->rep ? v : NULL;
}
int fs_ouvre(struct fdt *f, const char *chemin, int o)
{
    struct vnode *v = v_resout(racine, chemin);
    if (!v && o & O_CREE) {
        const char *nom;
        struct vnode *r = parent(chemin, &nom);
        if (r && r->ops->cree) v = r->ops->cree(r, nom, 0);
    }
    if (!v || (v->rep && o & O_ECR)) return -1;
    int d = fd_ouvre(f, v, (o & O_LECT ? F_LECTURE : 0) | (o & O_ECR ? F_ECRITURE : 0));
    if (d < 0) return -1;
    if (o & O_VIDE && o & O_ECR && !v->rep) {
        if (v->ops == &ffs_ops) { ffs_ecrit(&ffs, v->ino, "", 0); v->taille = 0; }
        else if (v->ops->cree == 0 && v->prive) v->taille = 0;   /* fichier en memoire */
    }
    if (o & O_AJOUT) fd_de(f, d)->pos = v->taille;
    return d;
}
int fs_mkdir(const char *chemin)
{
    const char *nom;
    struct vnode *r = parent(chemin, &nom);
    return r && r->ops->cree && r->ops->cree(r, nom, 1) ? 0 : -1;
}
int fs_supprime(const char *chemin)
{
    const char *nom;
    struct vnode *r = parent(chemin, &nom);
    return r && r->ops->supprime ? r->ops->supprime(r, nom) : -1;
}
int fs_stat(const char *chemin, struct entree_sys *e)
{
    struct vnode *v = v_resout(racine, chemin);
    if (!v) return -1;
    memset(e, 0, sizeof *e);
    strlcpy(e->nom, v->nom, sizeof e->nom); e->rep = v->rep; e->taille = v->taille;
    return 0;
}
uint8_t *fs_charge(const char *chemin, size_t *taille)
{
    struct vnode *v = v_resout(racine, chemin);
    if (!v || v->rep || !v->ops->lit || v->taille <= 0 || v->taille > FICHIER_MAX) return NULL;
    uint8_t *t = malloc((size_t)v->taille);
    if (t && v->ops->lit(v, 0, t, (size_t)v->taille) != v->taille) { free(t); t = NULL; }
    if (t) *taille = (size_t)v->taille;
    return t;
}

static void installe(const char *chemin, const void *contenu, size_t n)
{
    struct fdt f = {0};
    int d = fs_ouvre(&f, chemin, O_ECR | O_CREE | O_VIDE);
    if (d < 0 || fd_ecrit(&f, d, contenu, n) != (long)n) panique("installation de %s", chemin);
    fd_ferme(&f, d);
}
void fs_init(void)
{
    if (!ata_present()) ram = ramdisque;
    cache_init(&cache, NULL, NBLOCS);
    int neuf = ffs_monte(&ffs, &cache);
    if (neuf && ffs_formate(&ffs, &cache)) panique("formatage");
    racine = vnode_de(RACINE, "");
    static const char *const reps[] = { "/bin", "/dev", "/tmp", "/etc", "/www" };
    for (size_t i = 0; i < sizeof reps / sizeof *reps; i++) if (!v_resout(racine, reps[i])) fs_mkdir(reps[i]);
    /* les programmes incorpores au noyau sont (re)installes a chaque demarrage */
    for (const struct programme *p = programmes; p->nom; p++) {
        char c[64];
        ksnprintf(c, sizeof c, "/bin/%s", p->nom);
        installe(c, p->debut, (size_t)(p->fin - p->debut));
    }
    if (neuf) {
        static const char motd[] = "Bienvenue sur NOYAU-ESSAI.\n";
        static const char page[] = "<html><body>Page lue dans le systeme de fichiers de NOYAU-ESSAI.</body></html>\n";
        installe("/etc/motd", motd, sizeof motd - 1);
        installe("/www/index.html", page, sizeof page - 1);
    }
    struct vnode *tmp = v_racine(), *dev = v_racine();
    v_nul(dev, "nul");
    extern void tty_installe(struct vnode *dev);
    tty_installe(dev);
    v_monte(fs_vnode("/tmp"), tmp);
    v_monte(fs_vnode("/dev"), dev);
    fs_sync();
    kprintf("fichiers : ffs %s sur %s\n", neuf ? "formate" : "monte", ram ? "disque en memoire" : "disque IDE");
}
