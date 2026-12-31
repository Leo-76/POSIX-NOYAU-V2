/* Remplace !! et !n au debut de la ligne. Renvoie une nouvelle chaine, ou NULL si rien a faire. */
static char *expanse_historique(const char *l)
{
    if (l[0] != '!' || !hist_n) return NULL;
    const char *reste; int i;
    if (l[1] == '!') { i = hist_n - 1; reste = l + 2; }
    else if (isdigit((unsigned char)l[1])) { char *e; long k = strtol(l + 1, &e, 10); if (k < 1 || k > hist_n) return NULL; i = (int)k - 1; reste = e; }
    else return NULL;
    size_t n = strlen(hist[i]) + strlen(reste) + 1; char *o = malloc(n); snprintf(o, n, "%s%s", hist[i], reste); return o;
}

static void init_env(void)
{
    for (char **e = environ; *e; e++) { char *eq = strchr(*e, '='); if (!eq) continue; char *n = strndup(*e, (size_t)(eq - *e)); set_var(n, eq + 1); exporte_var(n); free(n); }
    if (!get_var("PATH")) set_var("PATH", "/usr/bin:/bin");
    if (!get_var("HOME")) set_var("HOME", "/");
    char b[4096]; if (getcwd(b, sizeof b)) set_var("PWD", b);
    if (!get_var("PS1")) set_var("PS1", "OSX:\\w\\$ ");
    if (!get_var("PS2")) set_var("PS2", "> ");
    { const char *v = get_var("PSH_V7"); if (v && !strcmp(v, "1")) mode_v7 = 1; }
    set_var("IFS", " \t\n");
}

int main(int argc, char **argv)
{
    pid_shell = getpid(); init_env();
    char *cmd = NULL; FILE *in = stdin; int ia = 1;
    setvbuf(stdin, NULL, _IONBF, 0);   /* read et les commandes lisent la suite de la meme entree */
    if (argc > 1 && !strcmp(argv[1], "--v7")) { mode_v7 = 1; argv++; argc--; }
    if (argc > 2 && !strcmp(argv[1], "-c")) { cmd = argv[2]; ia = 3; if (argc > 3) { nom_shell = argv[3]; ia = 4; } }
    else if (argc > 1) { in = fopen(argv[1], "r"); if (!in) { fprintf(stderr, "psh: %s: %s\n", argv[1], strerror(errno)); return 127; } nom_shell = argv[1]; nom_est_script = 1; ia = 2; }
    pos_args = argv + ia; pos_n = argc - ia;
    if (cmd) { int s = parse_et_lance(cmd, 0); fflush(stdout); return s; }
    interactif = !nom_est_script && isatty(0);
    if (interactif && in == stdin) hist_charge();
    if (interactif) { signal(SIGINT, SIG_IGN); signal(SIGQUIT, SIG_IGN); signal(SIGTSTP, SIG_IGN); }
    /* script ou entree : on lit par blocs complets (commandes composees sur plusieurs lignes) */
    char *acc = calloc(1, 1); size_t al = 0; char *ligne = NULL; size_t cap = 0; ssize_t r;
    for (;;) {
        if (interactif && in == stdin) {
            free(ligne); ligne = lit_ligne(al ? get_var("PS2") : invite(get_var("PS1"))); cap = 0;
            if (!ligne) r = -1;
            else {
                char *ex = expanse_historique(ligne);
                if (ex) { fputs(ex, stdout); free(ligne); ligne = ex; }
                hist_ajoute(ligne); r = (ssize_t)strlen(ligne);
            }
        } else {
            if (interactif) { fputs(al ? get_var("PS2") : invite(get_var("PS1")), stdout); fflush(stdout); }
            r = getline(&ligne, &cap, in);
        }
        if (r < 0) { if (interactif && errno == EINTR) { clearerr(in); putchar('\n'); free(acc); acc = calloc(1, 1); al = 0; continue; } break; }
        acc = realloc(acc, al + (size_t)r + 1); memcpy(acc + al, ligne, (size_t)r + 1); al += (size_t)r;
        if (!complet(acc)) continue;
        if (al) { parse_et_lance(acc, 0); fflush(stdout); }
        free(acc); acc = calloc(1, 1); al = 0;
    }
    if (al) { parse_et_lance(acc, 0); fflush(stdout); }
    if (interactif) putchar('\n');
    return statut;
}
