/* Les commandes, reunies en un programme choisi d'apres argv[0]. */
#include "u.h"

static int copie(int d)
{
    char t[1024];
    long n;
    while ((n = lit(d, t, sizeof t)) > 0) if (ecrit(1, t, n) != n) return 1;
    return n < 0;
}
static int c_cat(int ac, char **av)
{
    if (ac < 2) return copie(0);
    for (int i = 1; i < ac; i++) {
        int d = ouvre(av[i], O_LECT);
        if (d < 0 || copie(d)) { fdprintf(2, "cat: %s : illisible\n", av[i]); return 1; }
        ferme(d);
    }
    return 0;
}
static int par_nom(const void *a, const void *b) { return strcmp(((const struct entree_sys *)a)->nom, ((const struct entree_sys *)b)->nom); }
static int c_ls(int ac, char **av)
{
    static struct entree_sys e[128];
    const char *rep = ac > 1 ? av[1] : ".";
    int d = ouvre(rep, O_LECT), n = 0;
    if (d < 0) { fdprintf(2, "ls: %s : inconnu\n", rep); return 1; }
    while (n < 128 && !entree(d, n, &e[n])) n++;
    ferme(d);
    qsort(e, (size_t)n, sizeof *e, par_nom);
    for (int i = 0; i < n; i++) printf("%7ld  %s%s\n", e[i].taille, e[i].nom, e[i].rep ? "/" : "");
    return 0;
}
static int c_echo(int ac, char **av)
{
    for (int i = 1; i < ac; i++) printf("%s%s", i > 1 ? " " : "", av[i]);
    printf("\n");
    return 0;
}
static int c_mkdir(int ac, char **av) { return ac < 2 || mkdir(av[1]) ? (fdprintf(2, "mkdir: echec\n"), 1) : 0; }
static int c_rm(int ac, char **av) { return ac < 2 || unlink(av[1]) ? (fdprintf(2, "rm: echec\n"), 1) : 0; }
static int c_wc(int ac, char **av)
{
    (void)ac; (void)av;
    char t[512];
    long n, lignes = 0, mots = 0, octets = 0;
    int dedans = 0;
    while ((n = lit(0, t, sizeof t)) > 0)
        for (long i = 0; i < n; i++, octets++) {
            lignes += t[i] == '\n';
            if (isspace(t[i])) dedans = 0; else if (!dedans) dedans = 1, mots++;
        }
    printf("%ld %ld %ld\n", lignes, mots, octets);
    return 0;
}
static int c_ps(int ac, char **av)
{
    (void)ac; (void)av;
    static const char *const etats[] = { "dort", "pret", "arrete", "zombie" };
    printf("PID PERE GRP ETAT     TICS NOM\n");
    struct proc_sys p;
    for (int i = 1; i < 32; i++)
        if (proc_info(i, &p) == 1) printf("%3d %4d %3d %-6s %6lu %s\n", p.pid, p.pere, p.groupe, etats[p.etat & 3], p.tics, p.nom);
    return 0;
}
static int c_kill(int ac, char **av)
{
    int sig = 15, i = 1;
    if (ac > 1 && av[1][0] == '-') sig = atoi(av[i++] + 1);
    if (i >= ac || tue(atoi(av[i]), sig)) { fdprintf(2, "kill: echec\n"); return 1; }
    return 0;
}
static int c_sleep(int ac, char **av) { if (ac > 1) dort(atoi(av[1]) * 100L); return 0; }
static int c_sync(int ac, char **av) { (void)ac; (void)av; sync(); return 0; }
static int c_arret(int ac, char **av) { (void)ac; (void)av; printf("arret\n"); eteint(); return 0; }
static int c_etat(int ac, char **av)
{
    (void)ac; (void)av;
    struct stats_sys s;
    stats(&s);
    printf("pages libres %lu, fautes %lu, copies %lu, evictions %lu, retours %lu\n",
           s.pages_libres, s.fautes, s.copies, s.evictions, s.retours);
    printf("disque : %lu blocs lus, %lu ecrits ; %lu tics\n", s.disque_lus, s.disque_ecrits, s.tics);
    return 0;
}

static uint32_t adresse(const char *s)
{
    uint32_t a = 0;
    for (int i = 0; i < 4; i++) {
        char *fin;
        long x = strtol(s, &fin, 10);
        if (fin == s || x < 0 || x > 255 || (i < 3 && *fin != '.')) return 0;
        a = a << 8 | (uint32_t)x;
        s = fin + 1;
    }
    return a;
}
static int c_ping(int ac, char **av)
{
    uint32_t a = ac > 1 ? adresse(av[1]) : 0;
    if (!a) { fdprintf(2, "usage: ping A.B.C.D\n"); return 2; }
    int recus = 0;
    for (int i = 0; i < 3; i++) {
        long t = ping(a, i);
        if (t >= 0) recus++, printf("reponse %d de %s en %ld ms\n", i, av[1], t * 10);
    }
    printf("%d/3 recus\n", recus);
    return !recus;
}
static int c_http(int ac, char **av)
{
    uint32_t a = ac > 1 ? adresse(av[1]) : 0;
    if (!a) { fdprintf(2, "usage: http A.B.C.D [port] [chemin]\n"); return 2; }
    int d = tcp(a, ac > 2 ? atoi(av[2]) : 80);
    if (d < 0) { fdprintf(2, "http: connexion refusee\n"); return 1; }
    fdprintf(d, "GET %s HTTP/1.0\r\n\r\n", ac > 3 ? av[3] : "/");
    copie(d);
    ferme(d);
    return 0;
}
static const struct { const char *nom; int (*f)(int, char **); } commandes[] = {
    { "cat", c_cat }, { "ls", c_ls }, { "echo", c_echo }, { "mkdir", c_mkdir }, { "rm", c_rm }, { "wc", c_wc },
    { "ps", c_ps }, { "kill", c_kill }, { "sleep", c_sleep }, { "sync", c_sync }, { "arret", c_arret }, { "etat", c_etat },
    { "ping", c_ping }, { "http", c_http },
};
int main(int argc, char **argv)
{
    const char *n = argc ? argv[0] : "", *s = strrchr(n, '/');
    if (s) n = s + 1;
    for (size_t i = 0; i < sizeof commandes / sizeof *commandes; i++)
        if (!strcmp(n, commandes[i].nom)) return commandes[i].f(argc, argv);
    fdprintf(2, "boite: commande inconnue\n");
    return 127;
}
