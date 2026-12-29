/* Sockets du domaine local : import/bsd43/prise derriere des descripteurs.
 * Le passage de descripteurs de prise.c n'est pas branche. */
#include "proc.h"
#include "fs.h"
#include "../import/bsd43/prise.h"

static struct domaine dom;
static struct vnode vp[PNB];

static long p_lit(struct vnode *v, long pos, void *p, size_t n)
{
    (void)pos;
    long r = so_recoit(&dom, v->ino, p, n, NULL);
    if (r > 0) reveiller(&dom);
    return r;
}
static long p_ecrit(struct vnode *v, long pos, const void *p, size_t n)
{
    (void)pos;
    int pair = dom.s[v->ino].pair;
    if (pair >= 0 && dom.s[pair].n == PNMSG) return -2;
    long r = so_envoie(&dom, v->ino, p, n, -1);
    if (r > 0) reveiller(&dom);
    return r;
}
static void p_ferme(struct fichier *f) { so_ferme(&dom, f->v->ino); reveiller(&dom); }
static int p_pret(struct fichier *f)
{
    struct prise *p = &dom.s[f->v->ino];
    int r = p->n || p->nattente ? 1 : 0;
    if (p->pair >= 0) r |= dom.s[p->pair].n < PNMSG ? 4 : 0;
    else if (p->pair != -1) r |= 16;             /* l'autre bout est ferme */
    return r;
}
static const struct vops prise_ops = { p_lit, p_ecrit, 0, 0, 0, 0, p_ferme, &dom, p_pret };

void prise_init(void) { so_init(&dom); }
static int descripteur(struct fdt *f, int s)
{
    if (s < 0) return -1;
    vp[s] = (struct vnode){ .ops = &prise_ops, .ino = s };
    int d = fd_ouvre(f, &vp[s], F_LECTURE | F_ECRITURE);
    if (d < 0) so_ferme(&dom, s);
    return d;
}
static int numero(struct fdt *f, int d)
{
    struct fichier *x = fd_de(f, d);
    return x && x->v->ops == &prise_ops ? x->v->ino : -1;
}
int prise_cree(struct fdt *f, int type) { return descripteur(f, so_cree(&dom, type)); }
int prise_lie(struct fdt *f, int d, const char *nom) { return so_lie(&dom, numero(f, d), nom); }
int prise_ecoute(struct fdt *f, int d, int max) { return so_ecoute(&dom, numero(f, d), max); }
int prise_connecte(struct fdt *f, int d, const char *nom)
{
    int r = so_connecte(&dom, numero(f, d), nom);
    if (!r) reveiller(&dom);
    return r;
}
long prise_accepte(struct fdt *f, int d)
{
    int s = numero(f, d);
    if (s < 0 || !dom.s[s].ecoute) return -1;
    int n = so_accepte(&dom, s);
    return n < 0 ? -2 : descripteur(f, n);
}
