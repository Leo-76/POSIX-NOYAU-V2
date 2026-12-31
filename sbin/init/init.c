/* init (pid 1) : ouvre la console, note le demarrage, execute /etc/rc, lance getty sur les terminaux
   que /etc/ttys demande (sinon la console garde un shell root), recueille les orphelins.
   SIGHUP : relit /etc/ttys. */
#include <libc.h>
#include <utmpx.h>

#define NB_LIGNES 9
#define ECHECS_MAX 5                 /* arrets rapides de suite avant d'abandonner une ligne */

struct ligne { char nom[24]; pid_t pid; time_t depart; int voulue, echecs; };
static struct ligne lignes[NB_LIGNES];
static volatile sig_atomic_t relire;
static sigset_t masque_normal;

static void note_relire(int s) { (void)s; relire = 1; }
static void note_fils(int s) { (void)s; }

static void note(int type, pid_t pid, const char *ligne, const char *nom)
{
    struct utmpx u = { .ut_type = type, .ut_pid = pid };
    size_t n = strlen(ligne);
    strlcpy(u.ut_line, ligne, sizeof u.ut_line);
    strlcpy(u.ut_id, ligne + (n > 3 ? n - 3 : 0), sizeof u.ut_id);    /* comme login */
    strlcpy(u.ut_user, nom, sizeof u.ut_user);
    u.ut_tv.tv_sec = time(NULL);
    pututxline(&u);
    endutxent();
}
static pid_t lance(const char *chemin, const char *a1, const char *a2)
{
    pid_t p = fork();
    if (p) return p;
    signal(SIGHUP, SIG_DFL);
    signal(SIGCHLD, SIG_DFL);
    sigprocmask(SIG_SETMASK, &masque_normal, NULL);
    execl(chemin, a1, a2, (char *)0);
    perror(chemin);
    _exit(127);
}
/* lignes "terminal getty" ou "terminal off" ; # commence un commentaire */
static void lit_ttys(void)
{
    for (int i = 0; i < NB_LIGNES; i++) lignes[i].voulue = 0;
    FILE *f = fopen("/etc/ttys", "r");
    char l[128];
    while (f && fgets(l, sizeof l, f)) {
        l[strcspn(l, "#\n")] = 0;
        char *reste, *nom = strtok_r(l, " \t", &reste), *quoi = nom ? strtok_r(NULL, " \t", &reste) : NULL;
        if (!quoi || strcmp(quoi, "getty") || strlen(nom) >= sizeof lignes[0].nom) continue;
        struct ligne *x = NULL;
        for (int i = 0; i < NB_LIGNES; i++) if (!strcmp(lignes[i].nom, nom)) x = &lignes[i];
        for (int i = 0; !x && i < NB_LIGNES; i++) if (!lignes[i].nom[0]) x = &lignes[i], strcpy(x->nom, nom);
        if (x) x->voulue = 1, x->echecs = 0;
    }
    if (f) fclose(f);
    for (int i = 0; i < NB_LIGNES; i++)
        if (!lignes[i].voulue) {
            if (lignes[i].pid > 0) kill(lignes[i].pid, SIGHUP);      /* sa fin sera recueillie */
            else lignes[i].nom[0] = 0;
        }
}
static int console_getty(void)
{
    for (int i = 0; i < NB_LIGNES; i++) if (lignes[i].voulue && !strcmp(lignes[i].nom, "console")) return 1;
    return 0;
}
static pid_t lance_shell(void)
{
    pid_t p = fork();
    if (p) return p;
    signal(SIGHUP, SIG_DFL);
    signal(SIGCHLD, SIG_DFL);
    sigprocmask(SIG_SETMASK, &masque_normal, NULL);
    setsid(); tcsetpgrp(0, getpgrp());
    note(USER_PROCESS, getpid(), "console", "root");     /* la session de la console, pour who et users */
    const char *sh = getenv("SHELL");                    /* l'entree "shell psh" du menu */
    if (sh) execl(sh, strrchr(sh, '/') + 1, (char *)0);
    execlp("sh", "sh", (char *)0);
    perror("init: sh"); _exit(127);
}
int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    open("/dev/console", O_RDWR); dup(0); dup(0);
    note(BOOT_TIME, 0, "~", "");
    int fd = open("/etc/motd", O_RDONLY); char t[256]; ssize_t n = read(fd, t, sizeof t); write(1, t, n); close(fd);
    setenv("TERM", "noyau", 1);

    sigprocmask(SIG_SETMASK, NULL, &masque_normal);
    if (!access("/etc/rc", R_OK)) {                      /* services au demarrage */
        pid_t rc = lance("/bin/sh", "sh", "/etc/rc");
        while (rc > 0 && waitpid(rc, NULL, 0) < 0 && errno == EINTR) { }
    }

    /* SIGHUP et SIGCHLD ne sont pris que dans sigsuspend : aucun ne se perd */
    struct sigaction a = { 0 };
    a.sa_handler = note_relire; sigaction(SIGHUP, &a, NULL);
    a.sa_handler = note_fils; sigaction(SIGCHLD, &a, NULL);
    sigset_t bloques;
    sigemptyset(&bloques); sigaddset(&bloques, SIGHUP); sigaddset(&bloques, SIGCHLD);
    sigprocmask(SIG_BLOCK, &bloques, NULL);

    lit_ttys();
    pid_t shell = 0;
    for (;;) {
        if (relire) { relire = 0; lit_ttys(); }
        for (int i = 0; i < NB_LIGNES; i++) {
            struct ligne *x = &lignes[i];
            if (!x->voulue || x->pid > 0 || x->echecs >= ECHECS_MAX) continue;
            if (!strcmp(x->nom, "console") && shell > 0) continue;   /* apres la fin du shell */
            x->depart = time(NULL);
            x->pid = lance("/usr/libexec/getty", "getty", x->nom);
        }
        if (shell <= 0 && !console_getty()) shell = lance_shell();

        int st; pid_t p = waitpid(-1, &st, WNOHANG);
        if (p <= 0) { sigsuspend(&masque_normal); continue; }
        if (p == shell) {
            printf("[init] shell termine (%d), relance\n", WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st));
            shell = 0;
        }
        for (int i = 0; i < NB_LIGNES; i++) {
            struct ligne *x = &lignes[i];
            if (x->pid != p) continue;
            x->pid = 0;
            note(DEAD_PROCESS, p, x->nom, "");
            x->echecs = time(NULL) - x->depart < 2 ? x->echecs + 1 : 0;
            if (x->echecs == ECHECS_MAX) printf("[init] getty %s s'arrete aussitot : abandon jusqu'au prochain SIGHUP\n", x->nom);
            if (!x->voulue) x->nom[0] = 0;
        }
    }
}
