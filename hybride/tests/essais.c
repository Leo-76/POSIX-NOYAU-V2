/* Essais faits depuis le mode utilisateur. */
#include "u.h"
#define VERIF(nom, c) printf("ESSAI %s %s\n", nom, (c) ? "OK" : "ECHEC")
static volatile int partage = 1;
static int fils_code(void) { int st = -1; return attend(&st) < 0 ? -1 : st; }

static void processus(void)
{
    int p = fork(), st = -1;
    if (!p) { partage = 2; quitte(42); }
    int q = attend(&st);
    VERIF("fork-wait", p > 1 && q == p && st == 42 && partage == 1);
    VERIF("wait-sans-fils", attend(&st) == -1);
    p = fork();
    if (!p) { char *av[] = { "essais", "echo", "bonjour", 0 }; execv("/bin/essais", av); quitte(127); }
    VERIF("exec-arguments", fils_code() == 7);
    p = fork();
    if (!p) { int *volatile z = (int *)16; *z = 1; quitte(0); }
    VERIF("faute-tue", fils_code() == 139);
    p = fork();
    if (!p) { __asm__ volatile("cli"); quitte(0); }
    VERIF("instruction-privilegiee", fils_code() == 139);
    VERIF("pointeur-noyau-refuse", ecrit(1, (void *)0x100000, 10) == -1);
    char *t = sbrk(1 << 20);
    t[0] = 1; t[(1 << 20) - 1] = 2;
    VERIF("sbrk", t[0] + t[(1 << 20) - 1] == 3);
}

static void ordonnancement(void)
{
    /* trois fils qui calculent sans jamais rendre la main : seule l'horloge les departage */
    int pid[3], st;
    long fin = tics() + 150;
    for (int i = 0; i < 3; i++) {
        pid[i] = fork();
        if (!pid[i]) {
            if (i == 2) nice(20);
            unsigned long n = 0;
            long vus = 0, avant = -1;
            for (;;) {
                if (!(++n & 0xfff)) {
                    long t = tics();
                    if (t >= fin) break;
                    if (t != avant) vus++, avant = t;    /* tics pendant lesquels on a tourne */
                }
            }
            quitte((int)vus);
        }
    }
    int part[3] = {0};
    for (int k = 0; k < 3; k++) {
        int q = attend(&st);
        for (int i = 0; i < 3; i++) if (q == pid[i]) part[i] = st;
    }
    printf("parts en tics : %d %d, gentil (nice 20) %d\n", part[0], part[1], part[2]);
    VERIF("preemption", part[0] > 30 && part[1] > 30);
    VERIF("nice", part[2] < part[0] && part[2] < part[1]);
    long d = tics();
    dort(30);
    VERIF("sommeil", tics() - d >= 30 && tics() - d < 40);
    int p = fork();
    if (!p) { dort(100000); quitte(0); }
    dort(2);
    VERIF("kill", !tue(p, 15) && fils_code() == 143);
}

static void fichiers(void)
{
    char t[20000], u[20000];
    for (int i = 0; i < 20000; i++) t[i] = (char)(i * 7);
    int d = ouvre("/tmp/../etc/gros", O_ECR | O_CREE | O_VIDE);
    int ok = d >= 0 && ecrit(d, t, 20000) == 20000;
    ferme(d);
    d = ouvre("/etc/gros", O_LECT);
    int n = 0, r;
    while (d >= 0 && (r = (int)lit(d, u + n, n < 17000 ? 3000 : 20000 - n)) > 0) n += r;
    ferme(d);
    VERIF("ffs-fichier", ok && n == 20000 && !memcmp(t, u, 20000));
    VERIF("ffs-supprime", !unlink("/etc/gros") && ouvre("/etc/gros", O_LECT) < 0);
    struct entree_sys e;
    VERIF("repertoires", !mkdir("/etc/sous") && !chdir("/etc/sous") && (d = ouvre("f", O_ECR | O_CREE)) >= 0
          && ecrit(d, "abc", 3) == 3 && !ferme(d) && !stat_("/etc/sous/f", &e) && e.taille == 3
          && unlink("/etc/sous") == -1 && !unlink("f") && !chdir("/") && !unlink("/etc/sous"));
    d = ouvre("/", O_LECT);
    int vus = 0;
    for (int i = 0; !entree(d, i, &e); i++) vus += !strcmp(e.nom, "bin") || !strcmp(e.nom, "tmp");
    ferme(d);
    VERIF("liste", vus == 2);
    d = ouvre("/tmp/m", O_ECR | O_CREE);
    VERIF("tmp-memoire", d >= 0 && ecrit(d, "xyz", 3) == 3);
    ferme(d);
    d = ouvre("/dev/nul", O_LECT | O_ECR);
    VERIF("dev-nul", ecrit(d, "x", 1) == 1 && lit(d, u, 10) == 0);
    ferme(d);
}

static void grande_memoire(void)
{
    enum { N = 200 };
    long *t = sbrk(N * 4096), st;
    for (long i = 0; i < N; i++) t[i * 512] = i * 3 + 1;
    int p = fork(), code = -1;                  /* des pages sont alors dans l'echange */
    int ok = 1;
    for (long i = 0; i < N; i++) ok &= t[i * 512] == i * 3 + 1;
    if (!p) { for (long i = 0; i < N; i++) t[i * 512] = -i; quitte(ok ? 0 : 1); }
    st = attend(&code);
    for (long i = 0; i < N; i++) ok &= t[i * 512] == i * 3 + 1;
    VERIF("grande-memoire", st == p && code == 0 && ok);
}

static void tubes(void)
{
    int d[2], st;
    VERIF("tube-ouvre", !pipe(d));
    if (!fork()) {                               /* plus que le seuil haut : l'ecrivain attend */
        ferme(d[0]);
        char t[1000];
        for (int k = 0; k < 20; k++) { memset(t, 'a' + k, sizeof t); if (ecrit(d[1], t, sizeof t) != sizeof t) quitte(1); }
        quitte(0);
    }
    ferme(d[1]);
    char t[777];
    int total = 0, ok = 1, r;
    while ((r = (int)lit(d[0], t, sizeof t)) > 0)
        for (int i = 0; i < r; i++, total++) ok &= t[i] == 'a' + total / 1000;
    ferme(d[0]);
    attend(&st);
    VERIF("tube-mbuf", ok && total == 20000 && st == 0);
}

static void prises(void)
{
    int s = prise(1), st;
    VERIF("prise-ecoute", s >= 0 && !lie(s, "serveur") && !ecoute(s, 2));
    if (!fork()) {
        int c = prise(1);
        char t[16];
        if (connecte(c, "serveur") || ecrit(c, "salut", 5) != 5) quitte(1);
        quitte(lit(c, t, sizeof t) == 5 && !memcmp(t, "SALUT", 5) ? 0 : 2);
    }
    int c = accepte(s);
    char t[16];
    int ok = c >= 0 && lit(c, t, sizeof t) == 5 && !memcmp(t, "salut", 5) && ecrit(c, "SALUT", 5) == 5;
    attend(&st);
    ferme(c); ferme(s);
    VERIF("prise-locale", ok && st == 0);
}

int main(int argc, char **argv)
{
    if (argc > 2 && !strcmp(argv[1], "echo")) return !strcmp(argv[2], "bonjour") ? 7 : 1;
    processus();
    ordonnancement();
    fichiers();
    tubes();
    prises();
    grande_memoire();
    struct stats_sys s;
    stats(&s);
    printf("memoire : %lu copies, %lu evictions, %lu retours\n", s.copies, s.evictions, s.retours);
    return 0;
}
