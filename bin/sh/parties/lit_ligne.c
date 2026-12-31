/* ajoute une ligne (avec son saut de ligne) a l'entree e */
static int lit_ligne(struct entree *e, int suite)
{
    if (e->pos >= e->l.n) { e->pos = 0; e->l.n = 0; }
    if (e->texte) {
        if (!*e->texte) return 0;
        while (*e->texte) { ajoute(&e->l, *e->texte); if (*e->texte++ == '\n') break; }
        return 1;
    }
    if (e->fd == 0 && interactif) {
        static char l[1024];
        char inv[PATH_MAX + 16], d[PATH_MAX];
        const char *p = lit_var(suite ? "PS2" : "PS1");
        if (p) snprintf(inv, sizeof inv, "%s", p);
        else if (suite) snprintf(inv, sizeof inv, "> ");
        else snprintf(inv, sizeof inv, "OSX:%s%s ", getcwd(d, sizeof d) ? d : "?", geteuid() ? "$" : "#");
        invite_courante = inv;
        int r;
        while ((r = edite(l, sizeof l)) == -2) {
            recu[SIGINT] = 0; statut = 130; verifie_pieges();
            if (suite) { e->avance = 0; e->erreur = 1; e->ndocs = 0; return 0; }
        }
        if (!r) return 0;
        if (*l && (!nhist || strcmp(hist[nhist - 1], l))) {
            if (nhist == NH) { free(hist[0]); memmove(hist, hist + 1, (NH - 1) * sizeof *hist); nhist--; }
            hist[nhist++] = copie(l, strlen(l));
        }
        ajoute_s(&e->l, l); ajoute(&e->l, '\n');
        return 1;
    }
    /* octet par octet : rien n'est consomme au-dela du saut de ligne */
    char c; ssize_t r; int lu = 0;
    while ((r = read(e->fd, &c, 1)) == 1 || (r < 0 && errno == EINTR)) {
        if (r != 1) continue;
        lu = 1;
        if (c) ajoute(&e->l, c);
        if (c == '\n') break;
    }
    return lu;
}
