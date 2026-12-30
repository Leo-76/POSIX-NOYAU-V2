/* Petit shell : commandes, | , < > >>, & , ; , cd, exit. */
#include "u.h"
#define NMOTS 64

/* coupe la ligne en mots ; les operateurs sont des mots a part ; "..." et '...' gardent les espaces */
static int decoupe(const char *l, char *store, char **mots)
{
    int n = 0;
    while (*l && n < NMOTS - 1) {
        if (isspace(*l)) { l++; continue; }
        mots[n] = store;
        if (strchr("|<>&;", *l)) {
            *store++ = *l++;
            if (l[-1] == '>' && *l == '>') *store++ = *l++;
        } else
            while (*l && !isspace(*l) && !strchr("|<>&;", *l)) {
                if (*l == '"' || *l == '\'') {
                    char q = *l++;
                    while (*l && *l != q) *store++ = *l++;
                    if (*l) l++;
                } else *store++ = *l++;
            }
        *store++ = 0;
        n++;
    }
    mots[n] = 0;
    return n;
}

static _Noreturn void execute(char **m, int n)
{
    char *av[NMOTS];
    int k = 0;
    for (int i = 0; i < n; i++) {
        int sortie = !strcmp(m[i], ">"), ajout = !strcmp(m[i], ">>"), entree_ = !strcmp(m[i], "<");
        if (sortie || ajout || entree_) {
            if (++i >= n) { fdprintf(2, "sh: fichier manquant\n"); quitte(2); }
            int d = ouvre(m[i], entree_ ? O_LECT : O_ECR | O_CREE | (ajout ? O_AJOUT : O_VIDE));
            if (d < 0) { fdprintf(2, "sh: %s : ouverture impossible\n", m[i]); quitte(1); }
            dup2(d, entree_ ? 0 : 1);
            ferme(d);
        } else av[k++] = m[i];
    }
    av[k] = 0;
    if (!k) quitte(0);
    char chemin[96];
    size_t l = 0;
    if (!strchr(av[0], '/')) { strcpy(chemin, "/bin/"); l = 5; }
    strlcpy(chemin + l, av[0], sizeof chemin - l);
    execv(chemin, av);
    fdprintf(2, "sh: %s : commande inconnue\n", av[0]);
    quitte(127);
}

/* une suite de commandes reliees par des tubes */
static void tuyaux(char **m, int n, int fond)
{
    int pid[8], np = 0, entree_ = -1, chef = 0, ncom = 1;
    for (int i = 0; i < n; i++) ncom += !strcmp(m[i], "|");
    if (ncom > 8) { fdprintf(2, "sh: trop de commandes dans le tube (8 au plus)\n"); return; }
    for (int debut = 0; debut < n && np < 8;) {
        int fin = debut;
        while (fin < n && strcmp(m[fin], "|")) fin++;
        int t[2] = { -1, -1 };
        if (fin < n && pipe(t)) { fdprintf(2, "sh: tube impossible\n"); break; }
        int p = fork();
        if (p < 0) fdprintf(2, "sh: trop de processus\n");
        if (!p) {
            groupe(0, chef);
            if (!fond) avant_plan(0);
            ignore(2, 0);
            if (entree_ >= 0) { dup2(entree_, 0); ferme(entree_); }
            if (t[1] >= 0) { dup2(t[1], 1); ferme(t[1]); ferme(t[0]); }
            execute(m + debut, fin - debut);
        }
        if (p > 0) {
            if (!chef) chef = p;
            groupe(p, chef);
            pid[np++] = p;
        }
        if (entree_ >= 0) ferme(entree_);
        if (t[1] >= 0) ferme(t[1]);
        entree_ = t[0];
        debut = fin + 1;
    }
    if (entree_ >= 0) ferme(entree_);
    if (!np) return;
    if (fond) { printf("[%d]\n", chef); return; }
    avant_plan(chef);
    for (int reste = np, st; reste > 0;) {
        int q = attend(&st);
        if (q < 0) break;
        for (int i = 0; i < np; i++)
            if (pid[i] == q) {
                reste--;
                if (i == np - 1 && st >= 128) printf("\n(code %d)\n", st);
            }
    }
    avant_plan(0);
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    static char ligne[512], store[1024], *mots[NMOTS];
    groupe(0, 0);
    avant_plan(0);
    ignore(2, 1);                              /* ^C ne tue pas le shell */
    int d = ouvre("/etc/motd", O_LECT);
    if (d >= 0) {
        long n = lit(d, ligne, sizeof ligne);
        if (n > 0) ecrit(1, ligne, n);
        ferme(d);
    }
    for (;;) {
        while (recolte() > 0) ;                /* les taches de fond terminees rendent leur place */
        printf("essai$ ");
        long n = lit(0, ligne, sizeof ligne - 1);
        if (n < 0) continue;
        if (!n) { printf("exit\n"); return 0; }
        ligne[n] = 0;
        int nm = decoupe(ligne, store, mots);
        for (int debut = 0; debut < nm;) {
            int fin = debut;
            while (fin < nm && strcmp(mots[fin], ";") && strcmp(mots[fin], "&")) fin++;
            int fond = fin < nm && mots[fin][0] == '&';
            char **m = mots + debut;
            int k = fin - debut;
            if (k && !strcmp(m[0], "cd")) { if (chdir(k > 1 ? m[1] : "/")) printf("sh: cd : repertoire inconnu\n"); }
            else if (k && !strcmp(m[0], "exit")) return k > 1 ? atoi(m[1]) : 0;
            else if (k) tuyaux(m, k, fond);
            debut = fin + 1;
        }
    }
}
