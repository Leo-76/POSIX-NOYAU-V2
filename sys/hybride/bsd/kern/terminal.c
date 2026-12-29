#include <string.h>
#include "terminal.h"
#define CTRL(c) ((c) & 31)
void term_init(struct terminal *t) { memset(t, 0, sizeof *t); t->echo = 1; }
static void affiche(struct terminal *t, const char *s) { while (*s && t->ns < (int)sizeof t->sortie - 1) t->sortie[t->ns++] = *s++; }
static void echo_car(struct terminal *t, unsigned char c)
{
    if (!t->echo) return;
    char s[3] = { c, 0, 0 };
    if (c == '\n') affiche(t, "\r\n");
    else if (c < 32 && c != '\t') { s[0] = '^'; s[1] = c + 64; affiche(t, s); }
    else affiche(t, s);
}
static void efface(struct terminal *t)
{
    if (!t->nl) return;
    unsigned char c = t->ligne[--t->nl];
    if (t->echo) { affiche(t, "\b \b"); if (c < 32 && c != '\t') affiche(t, "\b \b"); }
}
static void valide(struct terminal *t)
{
    if (t->nlignes < 64 && t->np + t->nl <= (int)sizeof t->prets) {
        memcpy(t->prets + t->np, t->ligne, t->nl); t->np += t->nl; t->lignes[t->nlignes++] = t->nl;
    }
    t->nl = 0;
}
void term_frappe(struct terminal *t, unsigned char c)
{
    if (t->mode != T_BRUT) {
        if (c == CTRL('S')) { t->arrete = 1; return; }
        if (c == CTRL('Q')) { t->arrete = 0; return; }
        int s = c == CTRL('C') ? S_INT : c == 28 ? S_QUIT : c == CTRL('Z') ? S_STOP : S_AUCUN;
        if (s) { t->signal = s; t->nl = t->np = t->nlignes = 0; echo_car(t, c); return; }
    }
    if (t->mode != T_CANONIQUE) {
        if (t->np < (int)sizeof t->prets) t->prets[t->np++] = c;
        if (t->mode == T_CBREAK) echo_car(t, c);
        return;
    }
    if (c == '\r') c = '\n';
    if (c == 127 || c == CTRL('H')) efface(t);
    else if (c == CTRL('U')) { while (t->nl) efface(t); }
    else if (c == CTRL('W')) {
        while (t->nl && t->ligne[t->nl - 1] == ' ') efface(t);
        while (t->nl && t->ligne[t->nl - 1] != ' ') efface(t);
    }
    else if (c == CTRL('D')) valide(t);
    else if (c == '\n') { t->ligne[t->nl++] = c; echo_car(t, c); valide(t); }
    else if (t->nl < TLIGNE - 1) { t->ligne[t->nl++] = c; echo_car(t, c); }
}
int term_pret(const struct terminal *t) { return t->mode == T_CANONIQUE ? t->nlignes > 0 : t->np > 0; }
int term_lit(struct terminal *t, char *d, int max)
{
    int n;
    if (t->mode == T_CANONIQUE) {
        if (!t->nlignes) return -1;
        n = t->lignes[0] < max ? t->lignes[0] : max;
        t->lignes[0] -= n;
        if (!t->lignes[0]) memmove(t->lignes, t->lignes + 1, --t->nlignes * sizeof *t->lignes);
    } else {
        if (!t->np) return -1;
        n = t->np < max ? t->np : max;
    }
    memcpy(d, t->prets, n); memmove(t->prets, t->prets + n, t->np - n); t->np -= n;
    return n;
}
