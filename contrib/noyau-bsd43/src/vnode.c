#include <stdlib.h>
#include <string.h>
#include "vnode.h"
#define VMAX (1L << 20)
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
static const struct vops mem_ops = { mem_lit, mem_ecrit }, nul_ops = { nul_lit, nul_ecrit };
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
struct vnode *v_resout(struct vnode *v, const char *c)
{
    for (;;) {
        while (v && v->monte) v = v->monte;              /* franchit les points de montage */
        while (*c == '/') c++;
        if (!*c || !v) return v;
        size_t l = strcspn(c, "/");
        v = v->rep ? enfant(v, c, l) : 0;
        c += l;
    }
}
int v_monte(struct vnode *sur, struct vnode *racine) { if (!sur->rep || sur->monte || !racine->rep) return -1; sur->monte = racine; return 0; }
void v_detruit(struct vnode *v)
{
    if (!v) return;
    for (struct vnode *f = v->fils, *s; f; f = s) { s = f->frere; v_detruit(f); }
    v_detruit(v->monte); free(v->prive); free(v);
}
static struct fichier *de(struct fdt *f, int d) { return d >= 0 && d < NDESC ? f->d[d] : 0; }
int fd_ouvre(struct fdt *f, struct vnode *v)
{
    int d = 0, k = 0;
    while (d < NDESC && f->d[d]) d++;
    while (k < NDESC && f->table[k].refs) k++;
    if (!v || d == NDESC || k == NDESC) return -1;
    f->table[k] = (struct fichier){ v, 0, 1 }; f->d[d] = &f->table[k];
    return d;
}
int fd_ferme(struct fdt *f, int d) { struct fichier *x = de(f, d); if (!x) return -1; x->refs--; f->d[d] = 0; return 0; }
int fd_dup2(struct fdt *f, int a, int n)
{
    struct fichier *x = de(f, a);
    if (!x || n < 0 || n >= NDESC) return -1;
    if (a == n) return n;
    fd_ferme(f, n); f->d[n] = x; x->refs++;              /* meme position partagee */
    return n;
}
long fd_cherche(struct fdt *f, int d, long pos) { struct fichier *x = de(f, d); return x && pos >= 0 ? (x->pos = pos) : -1; }
long fd_lit(struct fdt *f, int d, void *p, size_t n)
{
    struct fichier *x = de(f, d); if (!x) return -1;
    long r = x->v->ops->lit(x->v, x->pos, p, n); if (r > 0) x->pos += r;
    return r;
}
long fd_ecrit(struct fdt *f, int d, const void *p, size_t n)
{
    struct fichier *x = de(f, d); if (!x) return -1;
    long r = x->v->ops->ecrit(x->v, x->pos, p, n); if (r > 0) x->pos += r;
    return r;
}
long fd_readv(struct fdt *f, int d, const struct morceau *m, int n)
{
    long total = 0;
    for (int i = 0; i < n; i++) {
        long r = fd_lit(f, d, m[i].base, m[i].lg);
        if (r < 0) return total ? total : -1;
        total += r;
        if ((size_t)r < m[i].lg) break;
    }
    return total;
}
long fd_writev(struct fdt *f, int d, const struct morceau *m, int n)
{
    long total = 0;
    for (int i = 0; i < n; i++) { long r = fd_ecrit(f, d, m[i].base, m[i].lg); if (r < 0) return total ? total : -1; total += r; }
    return total;
}
