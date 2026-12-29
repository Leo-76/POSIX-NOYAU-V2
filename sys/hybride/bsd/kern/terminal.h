/* Discipline de ligne : modes canonique, cbreak et brut */
#ifndef TERMINAL_H
#define TERMINAL_H
enum { T_CANONIQUE, T_CBREAK, T_BRUT };
enum { S_AUCUN, S_INT, S_QUIT, S_STOP };
#define TLIGNE 256
struct terminal {
    int mode, echo, signal, arrete;
    char ligne[TLIGNE]; int nl;
    char prets[1024]; int np, lignes[64], nlignes;     /* lignes : longueurs validees */
    char sortie[2048]; int ns;                          /* ce qui part vers l'ecran */
};
void term_init(struct terminal *t);
void term_frappe(struct terminal *t, unsigned char c);
int  term_lit(struct terminal *t, char *d, int max);    /* -1 : rien ; 0 : fin de fichier */
int  term_pret(const struct terminal *t);                /* NOYAU-ESSAI : une lecture rendrait quelque chose */
#endif
