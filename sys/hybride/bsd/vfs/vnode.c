#include <stdlib.h>
#include <string.h>
#include "vnode.h"
/* NOYAU-ESSAI : adapte (voir vnode.h) */
#define VMAX (1L << 18)
static long mem_lit(struct vnode *v, long pos, void *p, size_t n)
{
    if (pos >= v->taille) return 0;
    if (n > (size_t)(v->taille - pos)) n = v->taille - pos;
    memcpy(p, (char *)v->prive + pos, n);
    return n;
}
static long mem_ecrit(struct vnode *v, long pos, const void *p, size_t n)
{
    if (pos < 0 || pos > VMAX || n > (size_t)(VMAX - pos)) return -1;
    long fin = pos + n;
    if (fin > v->taille) {
        char *q = realloc(v->prive, fin ? fin : 1);
        if (!q) return -1;
        memset(q + v->taille, 0, fin - v->taille);      /* un trou se lit comme des zeros */
        v->prive = q; v->taille = fin;
    }
    if (n) memcpy((char *)v->prive + pos, p, n);
    return n;
}
static long nul_lit(struct vnode *v, long pos, void *p, size_t n) { (void)v; (void)pos; (void)p; (void)n; return 0; }
static long nul_ecrit(struct vnode *v, long pos, const void *p, size_t n) { (void)v; (void)pos; (void)p; return n; }
static struct vnode *mem_cherche(struct vnode *r, const char *nom);
static struct vnode *mem_cree(struct vnode *r, const char *nom, int est_rep) { return v_cree(r, nom, est_rep); }
static int mem_supprime(struct vnode *r, const char *nom);
static int mem_entree(struct vnode *r, int rang, char *nom, int *est_rep, long *taille)
{
    for (struct vnode *v = r->fils; v; v = v->frere)
        if (!rang--) { strcpy(nom, v->nom); *est_rep = v->rep; *taille = v->taille; return 0; }
    return -1;
}
static const struct vops mem_ops = { mem_lit, mem_ecrit, mem_cherche, mem_cree, mem_supprime, mem_entree, 0, 0, 0 },
                         nul_ops = { nul_lit, nul_ecrit, 0, 0, 0, 0, 0, 0, 0 };
int v_en_memoire(const struct vnode *v) { return v->ops == &mem_ops; }
void (*fd_oubli)(struct fichier *);
struct vnode *v_racine(void)
{
    struct vnode *v = calloc(1, sizeof *v);
    if (v) { v->ops = &mem_ops; v->rep = 1; }
    return v;
}
static struct vnode *enfant(struct vnode *r, const char *nom, size_t l)
{
    for (struct vnode *v = r->fils; v; v = v->frere) if (strlen(v->nom) == l && !memcmp(v->nom, nom, l)) return v;
    return 0;
}
struct vnode *v_cree(struct vnode *r, const char *nom, int est_rep)
{
    if (r->monte) r = r->monte;
    size_t l = strlen(nom);
    if (!r->rep || !l || l >= sizeof r->nom || strchr(nom, '/') || enfant(r, nom, l)) return 0;
    struct vnode *v = v_racine();
    if (!v) return 0;
    v->rep = est_rep; memcpy(v->nom, nom, l); v->frere = r->fils; r->fils = v;
    return v;
}
struct vnode *v_nul(struct vnode *r, const char *nom) { struct vnode *v = v_cree(r, nom, 0); if (v) v->ops = &nul_ops; return v; }
static struct vnode *mem_cherche(struct vnode *r, const char *nom) { return enfant(r, nom, strlen(nom)); }
static int mem_supprime(struct vnode *r, const char *nom)
{
    for (struct vnode **p = &r->fils; *p; p = &(*p)->frere) {
        struct vnode *v = *p;
        if (strcmp(v->nom, nom)) continue;
        if (v->fils || v->monte || v->ouvert || (v->ops != &mem_ops && v->ops != &nul_ops)) return -1;
        *p = v->frere; free(v->prive); free(v);
        return 0;
    }
    return -1;
}
/* chaque composant est demande au systeme de fichiers du repertoire (vops->cherche) */
struct vnode *v_resout(struct vnode *v, const char *c)
{
    for (;;) {
        while (v && v->monte) v = v->monte;              /* franchit les points de montage */
        while (*c == '/') c++;
        if (!*c || !v) return v;
        size_t l = strcspn(c, "/");
        char nom[VNOM];
        if (l >= VNOM || !v->rep || !v->ops->cherche) return 0;
        memcpy(nom, c, l); nom[l] = 0;
        v = v->ops->cherche(v, nom);
        c += l;
    }
}
int v_monte(struct vnode *sur, struct vnode *racine) { if (!sur->rep || sur->monte || !racine->rep) return -1; sur->monte = racine; return 0; }

static struct fichier table[NFICHIERS];
struct fichier *fd_de(struct fdt *f, int d) { return d >= 0 && d < NDESC ? f->d[d] : 0; }
int fd_ouvre(struct fdt *f, struct vnode *v, int mode)
{
    int d = 0, k = 0;
    while (d < NDESC && f->d[d]) d++;
    while (k < NFICHIERS && table[k].refs) k++;
    if (!v || d == NDESC || k == NFICHIERS) return -1;
    table[k] = (struct fichier){ v, 0, 1, mode }; f->d[d] = &table[k];
    v->ouvert++;
    return d;
}
int fd_ferme(struct fdt *f, int d)
{
    struct fichier *x = fd_de(f, d);
    if (!x) return -1;
    f->d[d] = 0;
    if (!--x->refs) { x->v->ouvert--; if (x->v->ops->ferme) x->v->ops->ferme(x); if (fd_oubli) fd_oubli(x); }
    return 0;
}
void fd_ferme_tout(struct fdt *f) { for (int d = 0; d < NDESC; d++) fd_ferme(f, d); }
void fd_copie(const struct fdt *pere, struct fdt *fils)
{
    *fils = *pere;
    for (int d = 0; d < NDESC; d++) if (fils->d[d]) fils->d[d]->refs++;
}
int fd_dup2(struct fdt *f, int a, int n)
{
    struct fichier *x = fd_de(f, a);
    if (!x || n < 0 || n >= NDESC) return -1;
    if (a == n) return n;
    fd_ferme(f, n); f->d[n] = x; x->refs++;              /* meme position partagee */
    return n;
}
long fd_lit(struct fdt *f, int d, void *p, size_t n)
{
    struct fichier *x = fd_de(f, d); if (!x || !(x->mode & F_LECTURE) || !x->v->ops->lit) return -1;
    long r = x->v->ops->lit(x->v, x->pos, p, n); if (r > 0) x->pos += r;
    return r;
}
long fd_ecrit(struct fdt *f, int d, const void *p, size_t n)
{
    struct fichier *x = fd_de(f, d); if (!x || !(x->mode & F_ECRITURE) || !x->v->ops->ecrit) return -1;
    long r = x->v->ops->ecrit(x->v, x->pos, p, n); if (r > 0) x->pos += r;
    return r;
}
