/* Terminal sur le port serie : discipline de ligne import/bsd43/terminal (canonique, effacement,
 * ^U, ^W, ^D, ^C, ^\), groupes d'avant-plan import/bsd43/processus. */
#include "proc.h"
#include "../import/bsd43/terminal.h"

static struct terminal term;
static void vide_sortie(void) { serie_ecrit(term.sortie, (size_t)term.ns); term.ns = 0; }

void tty_interruption(void)              /* appelee apres l'acquittement de l'IRQ 4 */
{
    for (int c; (c = serie_lit()) >= 0;) {
        term_frappe(&term, (unsigned char)c);
        vide_sortie();
    }
    int s = term.signal;
    term.signal = S_AUCUN;
    reveiller(&term);
    if (s == S_INT || s == S_QUIT) proc_tue(-table.avant_plan, s == S_INT ? SINT : STERM);
}
static long c_lit(struct vnode *v, long pos, void *p, size_t n)
{
    (void)v; (void)pos;
    if (pr_lit_terminal(&table, pid_courant)) return -1;     /* tache de fond : arretee (SIGTTIN) */
    int r = term_lit(&term, p, (int)n);
    return r < 0 ? -2 : r;
}
static long c_ecrit(struct vnode *v, long pos, const void *p, size_t n)
{
    (void)v; (void)pos;
    for (size_t i = 0; i < n; i++) { char x = ((const char *)p)[i]; if (x == '\n') serie_car('\r'); serie_car(x); }
    return (long)n;
}
static int c_pret(struct fichier *f) { (void)f; return 4 | term_pret(&term); }
static const struct vops tty_ops = { c_lit, c_ecrit, 0, 0, 0, 0, 0, &term, c_pret };
void tty_installe(struct vnode *dev)
{
    term_init(&term);
    struct vnode *v = v_cree(dev, "tty", 0);
    if (v) v->ops = &tty_ops;
}
