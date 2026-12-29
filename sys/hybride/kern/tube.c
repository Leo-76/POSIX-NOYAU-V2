/* Tubes : chaines de mbufs (import/bsd43/mbuf) derriere deux vnodes-descripteurs. */
#include "proc.h"
#include "fs.h"
#include "../import/bsd43/mbuf.h"

#define NTUBES 16
static struct tubek { struct tube t; struct vnode v; int lecteurs, redacteurs; } tubes[NTUBES];

static long t_lit(struct vnode *v, long pos, void *p, size_t n)
{
    (void)pos;
    struct tubek *k = v->prive;
    long r = tube_lit(&k->t, p, n);
    if (r > 0) reveiller(k);
    return r;                                    /* -2 : attendre ; 0 : fin */
}
static long t_ecrit(struct vnode *v, long pos, const void *p, size_t n)
{
    (void)pos;
    struct tubek *k = v->prive;
    if (!k->lecteurs) return -1;                 /* tube rompu */
    long r = tube_ecrit(&k->t, p, n);
    if (r > 0) reveiller(k);
    return r ? r : -2;                           /* plein : attendre */
}
static void t_ferme(struct fichier *f)
{
    struct tubek *k = f->v->prive;
    if (f->mode & F_LECTURE) k->lecteurs--; else k->redacteurs--;
    if (!k->redacteurs) k->t.ferme = 1;
    reveiller(k);
    if (!k->lecteurs && !k->redacteurs) tube_vide(&k->t);
}
static int t_pret(struct fichier *f)
{
    struct tubek *k = f->v->prive;
    if (f->mode & F_LECTURE) return (k->t.n ? 1 : 0) | (k->t.ferme ? 16 : 0);
    return (!k->lecteurs ? 16 : k->t.n < k->t.haut ? 4 : 0);
}
static const struct vops tube_ops = { t_lit, t_ecrit, 0, 0, 0, 0, t_ferme, 0, t_pret };

int tube_ouvre(struct fdt *f, int d[2])
{
    struct tubek *k = tubes;
    while (k < tubes + NTUBES && (k->lecteurs || k->redacteurs)) k++;
    if (k == tubes + NTUBES) return -1;
    tube_init(&k->t, 4096);
    k->v = (struct vnode){ .ops = &tube_ops, .prive = k };
    d[0] = fd_ouvre(f, &k->v, F_LECTURE);
    d[1] = fd_ouvre(f, &k->v, F_ECRITURE);
    if (d[0] < 0 || d[1] < 0) {
        if (d[0] >= 0) { k->lecteurs = 1; fd_ferme(f, d[0]); }
        return -1;
    }
    k->lecteurs = k->redacteurs = 1;
    return 0;
}
