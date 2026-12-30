#include <string.h>
#include "ffs.h"
/* Un groupe : bloc 0 = occupation (fragments puis inodes), blocs 1 a 4 = inodes, le reste = donnees */
#define DONNEES 8
struct carte { unsigned char frag[BGROUPE], ino[NINODES]; };
_Static_assert(sizeof(struct carte) <= TBLOC, "carte");
#define PAR_BLOC ((int)(TBLOC / sizeof(struct inode)))
_Static_assert(1 + (NINODES + 15) / 16 <= DONNEES && sizeof(struct inode) <= 64, "inodes");

static void lit_bloc(struct ffs *f, int b, void *d) { struct tampon *t = cache_lit(f->c, b); memcpy(d, t->d, TBLOC); cache_rend(f->c, t, 0); }
static void met(struct ffs *f, int b, int dec, const void *s, int n)
{
    struct tampon *t = cache_lit(f->c, b); memcpy(t->d + dec, s, n); cache_rend(f->c, t, 1);
}
static void lit_carte(struct ffs *f, int g, struct carte *k)
{
    struct tampon *t = cache_lit(f->c, g * BGROUPE); memcpy(k, t->d, sizeof *k); cache_rend(f->c, t, 0);
}
static void met_carte(struct ffs *f, int g, const struct carte *k) { met(f, g * BGROUPE, 0, k, sizeof *k); }
int ffs_inode(struct ffs *f, int ino, struct inode *i)
{
    if (ino < 0 || ino >= NGROUPES * NINODES) return -1;
    int n = ino % NINODES;
    struct tampon *t = cache_lit(f->c, GROUPE_DE(ino) * BGROUPE + 1 + n / PAR_BLOC);
    memcpy(i, t->d + (n % PAR_BLOC) * sizeof *i, sizeof *i); cache_rend(f->c, t, 0);
    return 0;
}
static void met_inode(struct ffs *f, int ino, const struct inode *i)
{
    int n = ino % NINODES;
    met(f, GROUPE_DE(ino) * BGROUPE + 1 + n / PAR_BLOC, (n % PAR_BLOC) * sizeof *i, i, sizeof *i);
}
int ffs_frags_libres(struct ffs *f, int g)
{
    struct carte k; int n = 0; lit_carte(f, g, &k);
    for (int i = 0; i < BGROUPE; i++) n += !k.frag[i];
    return n;
}
/* nf fragments contigus dans un meme bloc ; on essaie le groupe prefere, puis les suivants */
static int alloue(struct ffs *f, int prefere, int nf)
{
    for (int e = 0; e < NGROUPES; e++) {
        int g = (prefere + e) % NGROUPES; struct carte k; lit_carte(f, g, &k);
        /* un reste prend de preference un bloc deja entame, pour garder des blocs entiers */
        for (int passe = 0; passe < 2; passe++)
            for (int b = DONNEES; b < BGROUPE; b += FRAGS) {
                int occupes = 0; for (int i = 0; i < FRAGS; i++) occupes += k.frag[b + i];
                if (nf < FRAGS && !passe && !occupes) continue;
                for (int d = 0, suite = 0; d < FRAGS; d++) {
                    suite = k.frag[b + d] ? 0 : suite + 1;
                    if (suite == nf) {
                        static const unsigned char zero[TBLOC];
                        int debut = b + d - nf + 1;
                        for (int i = 0; i < nf; i++) { k.frag[debut + i] = 1; met(f, g * BGROUPE + debut + i, 0, zero, TBLOC); }
                        met_carte(f, g, &k);
                        return g * BGROUPE + debut;
                    }
                }
            }
    }
    return -1;
}
static void libere(struct ffs *f, int b, int nf)
{
    struct carte k; int g = b / BGROUPE; lit_carte(f, g, &k);
    for (int i = 0; i < nf; i++) k.frag[b % BGROUPE + i] = 0;
    met_carte(f, g, &k);
}
/* politique des repertoires : parmi les groupes au moins aussi libres que la moyenne en inodes, le moins charge en repertoires */
static int groupe_repertoire(struct ffs *f)
{
    int libres[NGROUPES], reps[NGROUPES], somme = 0, choix = -1;
    for (int g = 0; g < NGROUPES; g++) {
        struct carte k; lit_carte(f, g, &k); libres[g] = reps[g] = 0;
        for (int i = 0; i < NINODES; i++) { libres[g] += !k.ino[i]; reps[g] += k.ino[i] == F_REPERTOIRE; }
        somme += libres[g];
    }
    for (int g = 0; g < NGROUPES; g++)
        if (libres[g] && libres[g] * NGROUPES >= somme && (choix < 0 || reps[g] < reps[choix])) choix = g;
    return choix < 0 ? 0 : choix;
}
static int nouvel_inode(struct ffs *f, int prefere, int type)
{
    for (int e = 0; e < NGROUPES; e++) {
        int g = (prefere + e) % NGROUPES; struct carte k; lit_carte(f, g, &k);
        for (int i = 0; i < NINODES; i++) if (!k.ino[i]) {
            k.ino[i] = type; met_carte(f, g, &k);
            struct inode n = { .type = type }; met_inode(f, g * NINODES + i, &n);
            return g * NINODES + i;
        }
    }
    return -1;
}
/* NOYAU-BSD : marque dans la fin libre du premier bloc, pour reconnaitre un disque deja formate */
#define MARQUE "ESSAIFS1"
#define MARQUE_A 1000
_Static_assert(sizeof(struct carte) <= MARQUE_A, "marque");
int ffs_monte(struct ffs *f, struct cache *c)
{
    f->c = c;
    struct tampon *t = cache_lit(c, 0);
    int ok = t && !memcmp(t->d + MARQUE_A, MARQUE, sizeof MARQUE);
    if (t) cache_rend(c, t, 0);
    return ok ? 0 : -1;
}
int ffs_formate(struct ffs *f, struct cache *c)
{
    if (c->nblocs < NGROUPES * BGROUPE) return -1;
    f->c = c;
    static const unsigned char zero[TBLOC];
    for (int g = 0; g < NGROUPES; g++) {
        for (int b = 0; b < DONNEES; b++) met(f, g * BGROUPE + b, 0, zero, TBLOC);
        struct carte k; memset(&k, 0, sizeof k);
        for (int i = 0; i < DONNEES; i++) k.frag[i] = 1;
        met_carte(f, g, &k);
    }
    if (nouvel_inode(f, 0, F_REPERTOIRE) != RACINE) return -1;
    met(f, 0, MARQUE_A, MARQUE, sizeof MARQUE);
    return 0;
}
/* les blocs logiques : n'alloue rien, rend les adresses enregistrees */
static int adresse(struct ffs *f, const struct inode *i, int l)
{
    if (l < NDIRECT) return i->direct[l];
    int table[NINDIRECT]; lit_bloc(f, i->indirect, table);
    return table[l - NDIRECT];
}
static int frags_de(int taille, int l)   /* fragments du bloc logique l */
{
    int reste = taille - l * FRAGS * TBLOC;
    return reste >= FRAGS * TBLOC ? FRAGS : (reste + TBLOC - 1) / TBLOC;
}
static int nblocs(int taille) { return (taille + FRAGS * TBLOC - 1) / (FRAGS * TBLOC); }
static void vide(struct ffs *f, struct inode *i)
{
    for (int l = 0; l < nblocs(i->taille); l++) libere(f, adresse(f, i, l), frags_de(i->taille, l));
    if (i->indirect) libere(f, i->indirect, 1);
    memset(i->direct, 0, sizeof i->direct); i->indirect = 0; i->taille = 0;
}
/* NOYAU-BSD : ecrit n octets dans des blocs neufs decrits par i (vide au depart) ; en cas d'echec, les rend */
static int remplit(struct ffs *f, int ino, struct inode *i, const void *src, int n)
{
    int table[NINDIRECT]; memset(table, 0, sizeof table);
    for (int l = 0; l < nblocs(n); l++) {
        /* un gros fichier change de groupe tous les MAXBPG blocs, pour ne pas remplir le sien */
        int g = (GROUPE_DE(ino) + l / MAXBPG) % NGROUPES, nf = frags_de(n, l), b = alloue(f, g, nf);
        if (b < 0) goto plein;
        for (int k = 0; k < nf; k++) {
            int dec = l * FRAGS * TBLOC + k * TBLOC, t = n - dec < TBLOC ? n - dec : TBLOC;
            met(f, b + k, 0, (const char *)src + dec, t);
        }
        if (l < NDIRECT) i->direct[l] = b;
        else {
            if (!i->indirect) { int x = alloue(f, GROUPE_DE(ino), 1); if (x < 0) { libere(f, b, nf); goto plein; } i->indirect = x; }
            table[l - NDIRECT] = b; met(f, i->indirect, 0, table, sizeof table);
        }
        i->taille = l * FRAGS * TBLOC + (n - l * FRAGS * TBLOC < FRAGS * TBLOC ? n - l * FRAGS * TBLOC : FRAGS * TBLOC);
    }
    i->taille = n;
    return 0;
plein:
    vide(f, i);
    return -1;
}
/* NOYAU-BSD : l'ancien contenu n'est rendu qu'une fois le nouveau ecrit, pour ne rien perdre sur un disque
   plein. Sans place pour les deux, un contenu qui ne grandit pas (repertoire) reprend les blocs de l'ancien. */
int ffs_ecrit(struct ffs *f, int ino, const void *src, int n)
{
    struct inode i;
    if (ffs_inode(f, ino, &i) || !i.type || n < 0 || nblocs(n) > NDIRECT + NINDIRECT) return -1;
    struct inode neuf = { .type = i.type };
    if (!remplit(f, ino, &neuf, src, n)) vide(f, &i);
    else {
        if (n > i.taille) return -1;
        vide(f, &i);
        if (remplit(f, ino, &neuf, src, n)) { met_inode(f, ino, &i); return -1; }
    }
    met_inode(f, ino, &neuf);
    return n;
}
int ffs_lit(struct ffs *f, int ino, void *dst, int max)
{
    struct inode i;
    if (ffs_inode(f, ino, &i) || !i.type) return -1;
    int n = i.taille < max ? i.taille : max;
    for (int dec = 0; dec < n; dec += TBLOC) {
        struct tampon *t = cache_lit(f->c, adresse(f, &i, dec / (FRAGS * TBLOC)) + dec / TBLOC % FRAGS);
        memcpy((char *)dst + dec, t->d, n - dec < TBLOC ? n - dec : TBLOC);
        cache_rend(f->c, t, 0);
    }
    return n;
}
int ffs_lit_a(struct ffs *f, int ino, int dec, void *dst, int n)
{
    struct inode i;
    if (ffs_inode(f, ino, &i) || !i.type || dec < 0 || n < 0) return -1;
    if (dec >= i.taille) return 0;
    if (n > i.taille - dec) n = i.taille - dec;
    for (int fait = 0; fait < n;) {
        int p = dec + fait, d = p % TBLOC, k = TBLOC - d < n - fait ? TBLOC - d : n - fait;
        struct tampon *t = cache_lit(f->c, adresse(f, &i, p / (FRAGS * TBLOC)) + p / TBLOC % FRAGS);
        memcpy((char *)dst + fait, t->d + d, k);
        cache_rend(f->c, t, 0);
        fait += k;
    }
    return n;
}
struct entree { int ino; char nom[NOM]; };          /* ino < 0 : libre */
#define MAXENT 256
static int lit_rep(struct ffs *f, int rep, struct entree *e)
{
    struct inode i;
    if (ffs_inode(f, rep, &i) || i.type != F_REPERTOIRE) return -1;
    return ffs_lit(f, rep, e, MAXENT * sizeof *e) / (int)sizeof *e;
}
static int trouve(const struct entree *e, int n, const char *nom)
{
    for (int k = 0; k < n; k++) if (e[k].ino >= 0 && !strcmp(e[k].nom, nom)) return k;
    return -1;
}
int ffs_cherche(struct ffs *f, int rep, const char *nom)
{
    struct entree e[MAXENT]; int n = lit_rep(f, rep, e), k = n < 0 ? -1 : trouve(e, n, nom);
    return k < 0 ? -1 : e[k].ino;
}
int ffs_cree(struct ffs *f, int rep, const char *nom, int type)
{
    struct entree e[MAXENT]; int n = lit_rep(f, rep, e), k = 0;
    if (n < 0 || !*nom || strlen(nom) >= NOM || strchr(nom, '/') || (type != F_FICHIER && type != F_REPERTOIRE) || trouve(e, n, nom) >= 0) return -1;
    while (k < n && e[k].ino >= 0) k++;
    if (k == MAXENT) return -1;
    int ino = nouvel_inode(f, type == F_REPERTOIRE ? groupe_repertoire(f) : GROUPE_DE(rep), type);
    if (ino < 0) return -1;
    memset(&e[k], 0, sizeof e[k]); e[k].ino = ino; strcpy(e[k].nom, nom);
    if (ffs_ecrit(f, rep, e, (k < n ? n : n + 1) * sizeof *e) < 0) {     /* NOYAU-BSD : rendre l'inode */
        struct inode libre = { .type = F_LIBRE }; met_inode(f, ino, &libre);
        struct carte c; lit_carte(f, GROUPE_DE(ino), &c); c.ino[ino % NINODES] = 0; met_carte(f, GROUPE_DE(ino), &c);
        return -1;
    }
    return ino;
}
int ffs_supprime(struct ffs *f, int rep, const char *nom)
{
    struct entree e[MAXENT], s[MAXENT]; int n = lit_rep(f, rep, e), k = n < 0 ? -1 : trouve(e, n, nom);
    if (k < 0) return -1;
    int ino = e[k].ino; struct inode i; ffs_inode(f, ino, &i);
    if (i.type == F_REPERTOIRE) { int m = lit_rep(f, ino, s); for (int j = 0; j < m; j++) if (s[j].ino >= 0) return -1; }
    e[k].ino = -1;
    if (ffs_ecrit(f, rep, e, n * sizeof *e) < 0) return -1;
    vide(f, &i); i.type = F_LIBRE; met_inode(f, ino, &i);
    struct carte c; lit_carte(f, GROUPE_DE(ino), &c); c.ino[ino % NINODES] = 0; met_carte(f, GROUPE_DE(ino), &c);
    return 0;
}
/* NOYAU-BSD : ajout, i-eme entree occupee d'un repertoire ; rend l'inode, ou -1 */
int ffs_entree(struct ffs *f, int rep, int rang, char *nom)
{
    struct entree e[MAXENT]; int n = lit_rep(f, rep, e);
    for (int k = 0; k < n; k++)
        if (e[k].ino >= 0 && !rang--) { strcpy(nom, e[k].nom); return e[k].ino; }
    return -1;
}
