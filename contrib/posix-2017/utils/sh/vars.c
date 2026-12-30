/* Shell variables. */
#include "sh.h"
extern char **environ;
static Var *vars;
Var *all_vars(void) { return vars; }
Var *findvar(const char *name) {
    for (Var *v = vars; v; v = v->next) if (!strcmp(v->name, name)) return v;
    return NULL;
}
const char *getvar(const char *name) { Var *v = findvar(name); return v ? v->value : NULL; }
/* value NULL only changes attributes. Returns -1 if read-only. */
int setvar(const char *name, const char *value, int flags) {
    Var *v = findvar(name);
    if (!v) {
        v = xrealloc(NULL, sizeof *v);
        *v = (Var){xstrdup(name), NULL, 0, NULL};
        Var **tail = &vars;                      /* kept sorted for listings */
        while (*tail && strcmp((*tail)->name, name) < 0) tail = &(*tail)->next;
        v->next = *tail; *tail = v;
    }
    if (value) {
        if (v->flags & V_READONLY) { fprintf(stderr, "sh: %s: read-only variable\n", name); return -1; }
        char *copy = xstrdup(value);
        free(v->value); v->value = copy;
        if (sh.opt_a) v->flags |= V_EXPORT;
    }
    v->flags |= flags;
    return 0;
}
void unsetvar(const char *name) {
    for (Var **p = &vars; *p; p = &(*p)->next)
        if (!strcmp((*p)->name, name)) { Var *v = *p; *p = v->next; free(v->name); free(v->value); free(v); return; }
}
char **environment(void) {
    static char **env; static int n;
    while (n) free(env[--n]);
    for (Var *v = vars; v; v = v->next) {
        if (!(v->flags & V_EXPORT) || !v->value) continue;
        env = xrealloc(env, (size_t)(n + 2) * sizeof *env);
        env[n] = xrealloc(NULL, strlen(v->name) + strlen(v->value) + 2);
        sprintf(env[n++], "%s=%s", v->name, v->value);
    }
    env = xrealloc(env, (size_t)(n + 1) * sizeof *env);
    env[n] = NULL;
    return env;
}
void import_environment(void) {
    for (char **e = environ; e && *e; e++) {
        char *eq = strchr(*e, '=');
        if (!eq) continue;
        char *name = xstrdup(*e);
        name[eq - *e] = 0;
        int ok = !isdigit((unsigned char)*name) && *name;
        for (char *s = name; *s; s++) if (!isalnum((unsigned char)*s) && *s != '_') ok = 0;
        if (ok) setvar(name, eq + 1, V_EXPORT);
        free(name);
    }
}
void quote_print(const char *s) {          /* print so that the shell reads it back */
    putchar('\'');
    for (; *s; s++) { if (*s == '\'') fputs("'\\''", stdout); else putchar(*s); }
    putchar('\'');
}
