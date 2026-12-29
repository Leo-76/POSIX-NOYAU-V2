#include <string.h>
#include "prise.h"
#define ROMPU (-2)
void so_init(struct domaine *d) { memset(d, 0, sizeof *d); }
static struct prise *p_(struct domaine *d, int s) { return s >= 0 && s < PNB && d->s[s].type ? &d->s[s] : 0; }
int so_cree(struct domaine *d, int type)
{
    if (type != PR_FLUX && type != PR_DGRAM) return -1;
    for (int i = 0; i < PNB; i++) if (!d->s[i].type) { memset(&d->s[i], 0, sizeof d->s[i]); d->s[i].type = type; d->s[i].pair = -1; return i; }
    return -1;
}
static int par_nom(struct domaine *d, const char *nom)
{
    for (int i = 0; i < PNB; i++) if (d->s[i].type && d->s[i].nom[0] && !strcmp(d->s[i].nom, nom)) return i;
    return -1;
}
int so_lie(struct domaine *d, int s, const char *nom)
{
    struct prise *p = p_(d, s);
    if (!p || p->nom[0] || !*nom || strlen(nom) >= sizeof p->nom || par_nom(d, nom) >= 0) return -1;
    strcpy(p->nom, nom);
    return 0;
}
int so_ecoute(struct domaine *d, int s, int max)
{
    struct prise *p = p_(d, s);
    if (!p || p->type != PR_FLUX || !p->nom[0]) return -1;
    p->ecoute = 1; p->max = max < 1 ? 1 : max > 4 ? 4 : max;
    return 0;
}
int so_connecte(struct domaine *d, int s, const char *nom)
{
    struct prise *p = p_(d, s); int c = par_nom(d, nom);
    if (!p || c < 0 || p->type != PR_FLUX || p->pair != -1 || p->ecoute) return -1;
    struct prise *e = &d->s[c];
    if (!e->ecoute || e->nattente >= e->max) return -1;
    int n = so_cree(d, PR_FLUX);                /* l'extremite cote serveur, en attente d'accept */
    if (n < 0) return -1;
    d->s[n].pair = s; p->pair = n; e->attente[e->nattente++] = n;
    return 0;
}
int so_accepte(struct domaine *d, int s)
{
    struct prise *p = p_(d, s);
    if (!p || !p->ecoute || !p->nattente) return -1;
    int n = p->attente[0];
    memmove(p->attente, p->attente + 1, --p->nattente * sizeof *p->attente);
    return n;
}
static long depose(struct prise *q, const void *p, size_t n, int droit)
{
    if (n > PTAMPON || q->n == PNMSG) return -1;
    struct message *m = &q->m[(q->tete + q->n++) % PNMSG];
    m->lg = n; m->droit = droit; memcpy(m->d, p, n);
    return n;
}
long so_envoie(struct domaine *d, int s, const void *b, size_t n, int droit)
{
    struct prise *p = p_(d, s);
    if (!p || p->pair < 0 || !n) return -1;
    if (p->type == PR_FLUX && n > PTAMPON) n = PTAMPON;     /* un flux accepte une partie */
    return depose(&d->s[p->pair], b, n, droit);
}
long so_envoie_a(struct domaine *d, int s, const void *b, size_t n, const char *nom)
{
    struct prise *p = p_(d, s); int c = par_nom(d, nom);
    if (!p || p->type != PR_DGRAM || c < 0 || d->s[c].type != PR_DGRAM) return -1;
    return depose(&d->s[c], b, n, -1);
}
long so_recoit(struct domaine *d, int s, void *b, size_t n, int *droit)
{
    struct prise *p = p_(d, s);
    if (droit) *droit = -1;
    if (!p) return -1;
    if (!p->n) return p->pair == ROMPU ? 0 : -2;
    size_t fait = 0;
    do {
        struct message *m = &p->m[p->tete];
        if (m->droit >= 0) { if (fait) break; if (droit) *droit = m->droit; }
        size_t k = (size_t)m->lg < n - fait ? (size_t)m->lg : n - fait;
        memcpy((char *)b + fait, m->d, k); fait += k;
        if (p->type == PR_DGRAM || k == (size_t)m->lg) { p->tete = (p->tete + 1) % PNMSG; p->n--; }   /* datagramme : le reste est perdu */
        else { memmove(m->d, m->d + k, m->lg - k); m->lg -= k; m->droit = -1; }
    } while (p->type == PR_FLUX && p->n && fait < n);
    return fait;
}
void so_ferme(struct domaine *d, int s)
{
    struct prise *p = p_(d, s);
    if (!p) return;
    if (p->pair >= 0) d->s[p->pair].pair = ROMPU;
    int na = p->nattente; p->nattente = 0;
    for (int i = 0; i < na; i++) so_ferme(d, p->attente[i]);
    p->type = 0; p->nom[0] = 0;
}
