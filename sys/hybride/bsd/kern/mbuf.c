#include <stdlib.h>
#include <string.h>
#include "mbuf.h"
long mbufs_pris;
void tube_init(struct tube *t, size_t haut) { memset(t, 0, sizeof *t); t->haut = haut; }
long tube_ecrit(struct tube *t, const void *s, size_t n)
{
    if (t->ferme) return -1;
    if (n > t->haut - t->n) n = t->haut - t->n;          /* seuil haut : l'ecrivain devra attendre */
    size_t fait = 0;
    while (fait < n) {
        struct mbuf *m = t->queue;
        if (!m || m->debut + m->lg == MLEN) {
            if (!(m = calloc(1, sizeof *m))) return fait ? (long)fait : -1;
            mbufs_pris++;
            if (t->queue) t->queue->suiv = m; else t->tete = m;
            t->queue = m;
        }
        size_t place = MLEN - m->debut - m->lg, k = n - fait < place ? n - fait : place;
        memcpy(m->d + m->debut + m->lg, (const char *)s + fait, k);
        m->lg += k; fait += k; t->n += k;
    }
    return fait;
}
long tube_lit(struct tube *t, void *d, size_t n)
{
    if (!t->n) return t->ferme ? 0 : -2;
    size_t fait = 0;
    while (fait < n && t->tete) {
        struct mbuf *m = t->tete;
        size_t k = n - fait < (size_t)m->lg ? n - fait : (size_t)m->lg;
        memcpy((char *)d + fait, m->d + m->debut, k);
        m->debut += k; m->lg -= k; fait += k; t->n -= k;
        if (!m->lg) { t->tete = m->suiv; if (!t->tete) t->queue = 0; free(m); mbufs_pris--; }
    }
    return fait;
}
void tube_vide(struct tube *t)
{
    while (t->tete) { struct mbuf *m = t->tete; t->tete = m->suiv; free(m); mbufs_pris--; }
    t->queue = 0; t->n = 0;
}
