/* make: macros, target and suffix (inference) rules, the standard special targets and options. */
#include "common.h"
#include <signal.h>
#include <utime.h>

enum { O_DEFAULT, O_FILE, O_ENV, O_CMDLINE };     /* where a macro came from */
typedef struct Macro { char *name, *value; int origin, immediate; struct Macro *next; } Macro;
typedef struct Str { char **v; int n, cap; } List;
typedef struct Cmds { char **v; int n, cap; int refs; } Cmds;
typedef struct Target {
    char *name; List deps; Cmds *cmds; int phony, precious, silent, ignore, hascolon, dcolon;
    int state; long long mtime; int exists, rebuilt;
    struct Target *extra;                         /* further double-colon rules */
    struct Target *next;
} Target;
static Macro *macros;
static Target *targets, **ttail = &targets;
static List suffixes;
static Target *default_rule, *first_target;
static int eflag, iflag, kflag, nflag, pflag, qflag, rflag, sflag, tflag;
static int failures_, need_update, did_something;
static const char *current_target;

static void add(List *l, char *s) {
    if (l->n + 2 > l->cap) l->v = xrealloc(l->v, (size_t)(l->cap = l->cap * 2 + 8) * sizeof *l->v);
    l->v[l->n++] = s; l->v[l->n] = NULL;
}
static char *ndup(const char *s, size_t n) { char *r = xrealloc(NULL, n + 1); memcpy(r, s, n); r[n] = 0; return r; }
typedef struct { char *s; size_t n, cap; } Text;
static void put(Text *t, const char *s, size_t n) {
    if (t->n + n + 1 > t->cap) t->s = xrealloc(t->s, t->cap = (t->n + n) * 2 + 64);
    memcpy(t->s + t->n, s, n); t->n += n; t->s[t->n] = 0;
}
static char *text_of(Text *t) { if (!t->s) return xstrdup(""); return t->s; }

/* ---- macros ---- */
static Macro *findmacro(const char *name) {
    for (Macro *m = macros; m; m = m->next) if (!strcmp(m->name, name)) return m;
    return NULL;
}
static void setmacro(const char *name, const char *value, int origin, int immediate) {
    Macro *m = findmacro(name);
    if (m) {
        int old = m->origin;
        if (old == O_CMDLINE && origin != O_CMDLINE) return;
        if (eflag && old == O_ENV && origin == O_FILE) return;
    } else {
        m = xrealloc(NULL, sizeof *m); memset(m, 0, sizeof *m);
        m->name = xstrdup(name); m->next = macros; macros = m;
    }
    char *v = xstrdup(value);
    free(m->value); m->value = v; m->origin = origin; m->immediate = immediate;
}
typedef struct { const char *target, *first, *newer, *stem, *member; } Auto;
static char *expand(const char *s, const Auto *a, int depth);
/* apply a function to every blank-separated word */
static char *words(const char *s, void (*fn)(Text *, const char *, size_t, void *), void *ctx) {
    Text t = {0};
    while (*s) {
        while (*s == ' ' || *s == '\t') s++;
        if (!*s) break;
        const char *e = s;
        while (*e && *e != ' ' && *e != '\t') e++;
        if (t.n) put(&t, " ", 1);
        fn(&t, s, (size_t)(e - s), ctx);
        s = e;
    }
    return text_of(&t);
}
static void dirpart(Text *t, const char *w, size_t n, void *ctx) {
    (void)ctx;
    size_t k = n;
    while (k && w[k - 1] != '/') k--;
    if (!k) put(t, ".", 1); else put(t, w, k > 1 ? k - 1 : 1);
}
static void filepart(Text *t, const char *w, size_t n, void *ctx) {
    (void)ctx;
    size_t k = n;
    while (k && w[k - 1] != '/') k--;
    put(t, w + k, n - k);
}
typedef struct { const char *from, *to; } Sub;
static void suffixsub(Text *t, const char *w, size_t n, void *ctx) {
    Sub *s = ctx;
    const char *pc = strchr(s->from, '%');
    if (pc) {                                   /* pattern form a%b=c%d */
        size_t pre = (size_t)(pc - s->from), post = strlen(pc + 1);
        if (n >= pre + post && !strncmp(w, s->from, pre) && !strncmp(w + n - post, pc + 1, post)) {
            const char *tp = strchr(s->to, '%');
            if (tp) { put(t, s->to, (size_t)(tp - s->to)); put(t, w + pre, n - pre - post); put(t, tp + 1, strlen(tp + 1)); }
            else put(t, s->to, strlen(s->to));
        } else put(t, w, n);
        return;
    }
    size_t l = strlen(s->from);
    if (n >= l && !strncmp(w + n - l, s->from, l)) { put(t, w, n - l); put(t, s->to, strlen(s->to)); }
    else put(t, w, n);
}
/* value of the reference whose text (without $() ) is ref */
static char *reference(const char *ref, const Auto *a, int depth) {
    char *colon = NULL;
    int level = 0;
    for (const char *p = ref; *p; p++) {
        if (*p == '(' || *p == '{') level++;
        else if (*p == ')' || *p == '}') level--;
        else if (*p == ':' && !level) { colon = (char *)p; break; }
    }
    char *name;
    {
        char *raw = colon ? ndup(ref, (size_t)(colon - ref)) : xstrdup(ref);
        name = expand(raw, a, depth + 1);
        free(raw);
    }
    char *value = NULL;
    if (strchr("@?<*%^+", *name) && (!name[1] || ((name[1] == 'D' || name[1] == 'F') && !name[2]))) {
        const char *v = !a ? NULL : *name == '@' ? a->target : *name == '?' || *name == '^' || *name == '+' ? a->newer : *name == '<' ? a->first : *name == '*' ? a->stem : a->member;
        v = v ? v : "";
        value = name[1] ? words(v, name[1] == 'D' ? dirpart : filepart, NULL) : xstrdup(v);
    } else {
        Macro *m = findmacro(name);
        value = !m ? xstrdup("") : m->immediate ? xstrdup(m->value) : expand(m->value, a, depth + 1);
    }
    free(name);
    if (colon) {
        char *spec = expand(colon + 1, a, depth + 1), *eq = strchr(spec, '=');
        if (eq) {
            *eq = 0;
            Sub s = {spec, eq + 1};
            char *r = words(value, suffixsub, &s);
            free(value); value = r;
        }
        free(spec);
    }
    return value;
}
static char *expand(const char *s, const Auto *a, int depth) {
    if (depth > 64) die(2, "recursive macro");
    Text t = {0};
    while (*s) {
        if (*s != '$') { put(&t, s++, 1); continue; }
        s++;
        if (*s == '$') { put(&t, "$", 1); s++; continue; }
        if (!*s) break;
        char *ref;
        if (*s == '(' || *s == '{') {
            char open = *s, close = open == '(' ? ')' : '}';
            const char *e = ++s;
            for (int level = 1; *e; e++) {
                if (*e == open) level++;
                else if (*e == close && !--level) break;
            }
            ref = ndup(s, (size_t)(e - s));
            s = *e ? e + 1 : e;
        } else ref = ndup(s++, 1);
        char *v = reference(ref, a, depth);
        put(&t, v, strlen(v));
        free(v); free(ref);
    }
    return text_of(&t);
}

/* ---- targets ---- */
static Target *target(const char *name) {
    for (Target *t = targets; t; t = t->next) if (!strcmp(t->name, name)) return t;
    Target *t = xrealloc(NULL, sizeof *t);
    memset(t, 0, sizeof *t);
    t->name = xstrdup(name);
    *ttail = t; ttail = &t->next;
    return t;
}
static int is_suffix(const char *s) {
    for (int i = 0; i < suffixes.n; i++) if (!strcmp(suffixes.v[i], s)) return 1;
    return 0;
}
static int is_inference(const char *name) {      /* ".s1" or ".s1.s2" */
    if (name[0] != '.' || strchr(name, '/')) return 0;
    if (is_suffix(name)) return 1;
    for (const char *d = strchr(name + 1, '.'); d; d = strchr(d + 1, '.')) {
        char *first = ndup(name, (size_t)(d - name));
        int ok = is_suffix(first) && is_suffix(d);
        free(first);
        if (ok) return 1;
    }
    return 0;
}
static void split(const char *s, List *out) {
    while (*s) {
        while (*s == ' ' || *s == '\t') s++;
        if (!*s) break;
        const char *e = s;
        while (*e && *e != ' ' && *e != '\t') e++;
        add(out, ndup(s, (size_t)(e - s)));
        s = e;
    }
}

/* ---- reading makefiles ---- */
typedef struct { FILE *f; const char *name; int line; char *ahead; } Input;
static char *physical(Input *in) {
    if (in->ahead) { char *r = in->ahead; in->ahead = NULL; return r; }
    char *s = NULL; size_t cap = 0;
    ssize_t n = getline(&s, &cap, in->f);
    if (n < 0) { free(s); return NULL; }
    if (n && s[n - 1] == '\n') s[--n] = 0;
    in->line++;
    return s;
}
/* join continuation lines: in macro and rule lines backslash-newline becomes one space */
static char *logical(Input *in) {
    char *s = physical(in);
    if (!s || *s == '\t') return s;
    size_t n = strlen(s);
    while (n && s[n - 1] == '\\') {
        char *more = physical(in);
        s[--n] = 0;
        if (!more) break;
        const char *m = more;
        while (*m == ' ' || *m == '\t') m++;
        while (n && (s[n - 1] == ' ' || s[n - 1] == '\t')) n--;
        s = xrealloc(s, n + strlen(m) + 2);
        s[n++] = ' ';
        strcpy(s + n, m);
        n += strlen(m);
        free(more);
    }
    return s;
}
static void command_line(Input *in, Cmds *c, const char *first) {
    Text t = {0};
    put(&t, first, strlen(first));
    while (t.n && t.s[t.n - 1] == '\\') {        /* keep backslash-newline for the shell */
        char *more = physical(in);
        if (!more) break;
        put(&t, "\n", 1);
        put(&t, more + (*more == '\t'), strlen(more + (*more == '\t')));
        free(more);
    }
    if (c->n + 1 > c->cap) c->v = xrealloc(c->v, (size_t)(c->cap = c->cap * 2 + 8) * sizeof *c->v);
    c->v[c->n++] = text_of(&t);
}
static void parse_stream(Input *in);
static void parse_file(const char *name, int optional) {
    FILE *f = strcmp(name, "-") ? fopen(name, "r") : stdin;
    if (!f) { if (optional) return; die(2, "%s: %s", name, strerror(errno)); }
    Input in = {f, name, 0, NULL};
    parse_stream(&in);
    if (f != stdin) fclose(f);
}
static char *strip(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    size_t n = strlen(s);
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\t')) s[--n] = 0;
    return s;
}
static void parse_stream(Input *in) {
    Cmds *cmds = NULL;                           /* rule accepting commands */
    Target *rule[256]; int nrule = 0;
    char *line;
    while ((line = logical(in))) {
        if (*line == '\t' && cmds) {
            if (!cmds->n) for (int i = 0; i < nrule; i++) {
                if (rule[i]->cmds && rule[i]->cmds != cmds && !is_inference(rule[i]->name) && !rule[i]->dcolon && rule[i]->cmds->refs >= 0) fprintf(stderr, "make: warning: overriding commands for %s\n", rule[i]->name);
                rule[i]->cmds = cmds;
            }
            const char *body = line + 1;
            while (*body == ' ' || *body == '\t') body++;
            if (*body) command_line(in, cmds, line + 1);
            free(line);
            continue;
        }
        char *hash = strchr(line, '#');
        if (hash && *line != '\t') *hash = 0;
        char *s = strip(line);
        if (!*s) { free(line); continue; }
        if (!strncmp(s, "include ", 8) || !strncmp(s, "-include ", 9)) {
            int optional = *s == '-';
            char *names = expand(s + (optional ? 9 : 8), NULL, 0);
            List l = {0};
            split(names, &l);
            for (int i = 0; i < l.n; i++) parse_file(l.v[i], optional);
            free(names); cmds = NULL;
            free(line);
            continue;
        }
        /* a macro definition has '=' before any ':' that is not part of an operator */
        char *eq = NULL, *colon = NULL;
        int level = 0;
        for (char *p = s; *p; p++) {
            if (*p == '$' && p[1] && (p[1] == '(' || p[1] == '{')) { level++; p++; continue; }
            if (level) { if (*p == ')' || *p == '}') level--; continue; }
            if (*p == '=') { eq = p; break; }
            if (*p == ':') {
                char *q = p; while (*q == ':') q++;
                if (*q == '=') { eq = q; break; }
                colon = p; break;
            }
        }
        if (eq) {
            char *op = eq;
            int kind = '=';
            if (op > s && strchr("?+!", op[-1])) kind = *--op;
            else if (op > s && op[-1] == ':') { kind = ':'; while (op > s && op[-1] == ':') op--; }
            *op = 0;
            char *name = expand(strip(s), NULL, 0), *value = eq + 1;
            while (*value == ' ' || *value == '\t') value++;
            Macro *m = findmacro(name);
            if (kind == '?') { if (!m) setmacro(name, value, O_FILE, 0); }
            else if (kind == ':') { char *v = expand(value, NULL, 0); setmacro(name, v, O_FILE, 1); free(v); }
            else if (kind == '!') {
                char *cmd = expand(value, NULL, 0);
                FILE *p = popen(cmd, "r");
                Text t = {0}; int c;
                while (p && (c = getc(p)) != EOF) { char ch = c == '\n' ? ' ' : (char)c; put(&t, &ch, 1); }
                if (p) pclose(p);
                if (t.n && t.s[t.n - 1] == ' ') t.s[--t.n] = 0;
                setmacro(name, text_of(&t), O_FILE, 0);
                free(cmd);
            } else if (kind == '+' && m) {
                char *add_ = m->immediate ? expand(value, NULL, 0) : xstrdup(value);
                Text t = {0};
                put(&t, m->value, strlen(m->value)); if (t.n) put(&t, " ", 1); put(&t, add_, strlen(add_));
                setmacro(name, text_of(&t), O_FILE, m->immediate);
                free(add_);
            } else setmacro(name, value, O_FILE, 0);
            free(name); free(line); cmds = NULL;
            continue;
        }
        if (!colon) die(2, "%s:%d: syntax error", in->name, in->line);
        int dcolon = colon[1] == ':';
        *colon = 0;
        char *rest = colon + 1 + dcolon, *semi = strchr(rest, ';');
        if (semi) *semi++ = 0;
        char *lhs = expand(s, NULL, 0), *rhs = expand(rest, NULL, 0);
        List names = {0}, deps = {0};
        split(lhs, &names); split(rhs, &deps);
        cmds = xrealloc(NULL, sizeof *cmds); memset(cmds, 0, sizeof *cmds);
        nrule = 0;
        for (int i = 0; i < names.n; i++) {
            const char *name = names.v[i];
            if (!strcmp(name, ".PHONY")) { for (int k = 0; k < deps.n; k++) target(deps.v[k])->phony = 1; }
            else if (!strcmp(name, ".PRECIOUS")) { for (int k = 0; k < deps.n; k++) target(deps.v[k])->precious = 1; }
            else if (!strcmp(name, ".SILENT")) { if (!deps.n) sflag = 1; for (int k = 0; k < deps.n; k++) target(deps.v[k])->silent = 1; }
            else if (!strcmp(name, ".IGNORE")) { if (!deps.n) iflag = 1; for (int k = 0; k < deps.n; k++) target(deps.v[k])->ignore = 1; }
            else if (!strcmp(name, ".SUFFIXES")) { if (!deps.n) suffixes.n = 0; for (int k = 0; k < deps.n; k++) add(&suffixes, xstrdup(deps.v[k])); }
            else if (!strcmp(name, ".DEFAULT")) { default_rule = target(name); if (nrule < 256) rule[nrule++] = default_rule; }
            else if (!strcmp(name, ".POSIX") || !strcmp(name, ".SCCS_GET") || !strcmp(name, ".NOTPARALLEL") || !strcmp(name, ".WAIT")) {}
            else {
                Target *t = target(name);
                int special = is_inference(name) && !deps.n;
                if (t->hascolon && t->dcolon != dcolon) die(2, "%s: mixed : and :: rules", name);
                if (dcolon && t->hascolon) {      /* separate rule for the same target */
                    Target *x = xrealloc(NULL, sizeof *x);
                    memset(x, 0, sizeof *x); x->name = t->name; x->dcolon = 1;
                    Target **tail = &t->extra;
                    while (*tail) tail = &(*tail)->extra;
                    *tail = x; t = x;
                }
                t->hascolon = 1; t->dcolon = dcolon;
                if (special) { t->cmds = NULL; }
                for (int k = 0; k < deps.n; k++) add(&t->deps, xstrdup(deps.v[k]));
                if (!first_target && (name[0] != '.' || strchr(name, '/'))) first_target = t;
                if (nrule < 256) rule[nrule++] = t;
            }
        }
        if (semi) {
            for (int i = 0; i < nrule; i++) rule[i]->cmds = cmds;
            command_line(in, cmds, strip(semi));
        }
        free(lhs); free(rhs); free(line);
    }
}

/* ---- building ---- */
static int modtime(const char *name, long long *t) {
    struct stat st;
    if (stat(name, &st)) return 0;
    *t = (long long)st.st_mtim.tv_sec * 1000000000LL + st.st_mtim.tv_nsec;
    return 1;
}
static void interrupted(int sig) {
    if (current_target && !nflag && !pflag && !qflag) {
        Target *t = target(current_target);
        struct stat st;
        if (!t->precious && !t->phony && !stat(current_target, &st) && !S_ISDIR(st.st_mode) && !unlink(current_target))
            fprintf(stderr, "make: removed %s\n", current_target);
    }
    signal(sig, SIG_DFL);
    raise(sig);
}
/* run the commands of one rule; returns 0 on success */
static int run_commands(Target *t, Cmds *c, const Auto *a) {
    int status = 0;
    for (int i = 0; i < c->n; i++) {
        char *line = expand(c->v[i], a, 0), *p = line;
        int silent = sflag || t->silent, ignore = iflag || t->ignore, always = 0;
        for (;; p++) {
            if (*p == '@') silent = 1; else if (*p == '-') ignore = 1; else if (*p == '+') always = 1;
            else if (*p != ' ' && *p != '\t') break;
        }
        if (strstr(c->v[i], "$(MAKE)") || strstr(c->v[i], "${MAKE}")) always = 1;
        if (!*p) { free(line); continue; }
        did_something = 1;
        if (qflag && !always) { need_update = 1; free(line); continue; }
        if (tflag && !always) { free(line); continue; }
        if (nflag || !silent) puts(p);
        fflush(stdout);
        if (!nflag || always) {
            pid_t pid = fork();
            if (pid < 0) die(2, "cannot fork");
            if (!pid) {
                Macro *sm = findmacro("SHELL");
                const char *shell = sm && sm->origin != O_ENV && *sm->value ? sm->value : "/bin/sh";
                execl(shell, "sh", ignore ? "-c" : "-ec", p, (char *)NULL);
                _exit(127);
            }
            int st;
            while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {}
            int code = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
            if (code) {
                fflush(stdout);
                fprintf(stderr, "make: [%s] error %d%s\n", t->name, code, ignore ? " (ignored)" : "");
                if (!ignore) {
                    long long now;
                    if (!t->precious && !t->phony && modtime(t->name, &now) && (!t->exists || now != t->mtime) && !unlink(t->name))
                        fprintf(stderr, "make: removed %s\n", t->name);
                    status = 1;
                    free(line);
                    break;
                }
            }
        }
        free(line);
    }
    if (tflag && !qflag && !t->phony && c->n) {
        if (!sflag) printf("touch %s\n", t->name);
        did_something = 1;
        if (!nflag) {
            int fd = open(t->name, O_WRONLY | O_CREAT, 0666);
            if (fd >= 0) close(fd);
            utime(t->name, NULL);
        }
    }
    return status;
}
/* find an inference rule for name: sets the commands, the implied source and the stem */
static Cmds *infer(const char *name, char **source, char **stem) {
    if (rflag && !suffixes.n) return NULL;
    size_t n = strlen(name);
    const char *base = strrchr(name, '/'); base = base ? base + 1 : name;
    const char *dot = strrchr(base, '.');
    for (int i = 0; i < suffixes.n; i++) {
        const char *s1 = suffixes.v[i];
        /* double suffix when the name has a known suffix, else single suffix */
        const char *s2 = dot && is_suffix(dot) ? dot : "";
        char *rname = xrealloc(NULL, strlen(s1) + strlen(s2) + 1);
        strcat(strcpy(rname, s1), s2);
        Target *r = NULL;
        for (Target *t = targets; t; t = t->next) if (!strcmp(t->name, rname)) r = t;
        free(rname);
        if (!r || !r->cmds) continue;
        size_t len = n - strlen(s2);
        char *src = xrealloc(NULL, len + strlen(s1) + 1);
        memcpy(src, name, len); strcpy(src + len, s1);
        long long mt;
        Target *known = NULL;
        for (Target *t = targets; t; t = t->next) if (!strcmp(t->name, src)) known = t;
        if (modtime(src, &mt) || (known && known->hascolon)) { *source = src; *stem = ndup(name, len); return r->cmds; }
        free(src);
    }
    return NULL;
}
static int make(Target *t);
static int make_rule(Target *t, Target *rule, int *rebuilt) {
    Cmds *cmds = rule->cmds;
    char *source = NULL, *stem = NULL;
    if ((!cmds || !cmds->n) && !t->phony && !rule->dcolon) {
        Cmds *c = infer(t->name, &source, &stem);
        if (c) cmds = c;
        else source = NULL;
    }
    List deps = {0};
    if (source) add(&deps, source);
    for (int i = 0; i < rule->deps.n; i++) if (!source || strcmp(source, rule->deps.v[i])) add(&deps, rule->deps.v[i]);
    int bad = 0;
    long long newest = 0; int any_rebuilt = 0;
    Text newer = {0};
    for (int i = 0; i < deps.n; i++) {
        Target *d = target(deps.v[i]);
        if (make(d)) { bad = 1; if (!kflag) return 1; continue; }
        if (d->rebuilt) any_rebuilt = 1;
        if (d->exists && d->mtime > newest) newest = d->mtime;
        if (!t->exists || !d->exists || d->rebuilt || d->mtime > t->mtime) {
            int seen = 0;
            for (int k = 0; k < i; k++) if (!strcmp(deps.v[k], d->name)) seen = 1;
            if (!seen) { if (newer.n) put(&newer, " ", 1); put(&newer, d->name, strlen(d->name)); }
        }
    }
    if (bad) { fprintf(stderr, "make: '%s' not remade because of errors\n", t->name); return 1; }
    int stale = t->phony || !t->exists || newest > t->mtime || any_rebuilt || (rule->dcolon && !deps.n);
    if (!cmds && default_rule && !t->exists && !rule->hascolon && !t->phony) { cmds = default_rule->cmds; source = t->name; stale = 1; }
    if (!t->exists && !rule->hascolon && !cmds && !t->phony) {
        fprintf(stderr, "make: no rule to make target '%s'\n", t->name);
        return 1;
    }
    if (!stale) return 0;
    if (cmds && cmds->n) {
        if (!stem) {                             /* $* for a target rule: the name without its suffix */
            const char *d = strrchr(t->name, '.');
            stem = d && is_suffix(d) ? ndup(t->name, (size_t)(d - t->name)) : xstrdup(t->name);
        }
        Auto a = {t->name, source ? source : deps.n ? deps.v[0] : "", text_of(&newer), stem, ""};
        char *member = NULL, *archive = NULL;
        const char *open = strchr(t->name, '(');
        size_t n = strlen(t->name);
        if (open && n && t->name[n - 1] == ')') {   /* archive(member) */
            archive = ndup(t->name, (size_t)(open - t->name)); member = ndup(open + 1, n - (size_t)(open - t->name) - 2);
            a.target = archive; a.member = member;
        }
        current_target = t->name;
        int r = run_commands(t, cmds, &a);
        current_target = NULL;
        if (r) return 1;
    }
    *rebuilt = 1;
    return 0;
}
static int make(Target *t) {
    if (t->state == 2) return 0;
    if (t->state == 3) return 1;
    if (t->state == 1) { fprintf(stderr, "make: circular dependency on %s ignored\n", t->name); return 0; }
    t->state = 1;
    t->exists = !t->phony && modtime(t->name, &t->mtime);
    int rebuilt = 0, r = 0;
    for (Target *rule = t; rule && !r; rule = rule->extra) r = make_rule(t, rule, &rebuilt);
    if (r) { t->state = 3; return 1; }
    t->state = 2;
    if (rebuilt) {
        t->rebuilt = 1;
        long long now;
        if (modtime(t->name, &now)) {
            t->rebuilt = !t->exists || now != t->mtime || nflag || qflag || t->deps.n == 0;
            t->exists = 1; t->mtime = now;
        }
    }
    return 0;
}

static const char default_rules[] =
    ".SUFFIXES: .o .c .y .l .a .sh .f .c~ .y~ .l~ .sh~ .f~\n"
    "MAKE=make\nAR=ar\nARFLAGS=-rv\nYACC=yacc\nYFLAGS=\nLEX=lex\nLFLAGS=\nLDFLAGS=\nCC=c99\nCFLAGS=-O1\nFC=fort77\nFFLAGS=-O1\nGET=get\nGFLAGS=\nSCCSFLAGS=\nSCCSGETFLAGS=-s\n"
    ".c:\n\t$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<\n"
    ".f:\n\t$(FC) $(FFLAGS) $(LDFLAGS) -o $@ $<\n"
    ".sh:\n\tcp $< $@\n\tchmod a+x $@\n"
    ".c.o:\n\t$(CC) $(CFLAGS) -c $<\n"
    ".f.o:\n\t$(FC) $(FFLAGS) -c $<\n"
    ".y.o:\n\t$(YACC) $(YFLAGS) $<\n\t$(CC) $(CFLAGS) -c y.tab.c\n\trm -f y.tab.c\n\tmv y.tab.o $@\n"
    ".l.o:\n\t$(LEX) $(LFLAGS) $<\n\t$(CC) $(CFLAGS) -c lex.yy.c\n\trm -f lex.yy.c\n\tmv lex.yy.o $@\n"
    ".y.c:\n\t$(YACC) $(YFLAGS) $<\n\tmv y.tab.c $@\n"
    ".l.c:\n\t$(LEX) $(LFLAGS) $<\n\tmv lex.yy.c $@\n"
    ".c.a:\n\t$(CC) -c $(CFLAGS) $<\n\t$(AR) $(ARFLAGS) $@ $*.o\n\trm -f $*.o\n";

static void print_database(void) {
    for (Macro *m = macros; m; m = m->next) printf("%s = %s\n", m->name, m->value);
    for (Target *t = targets; t; t = t->next) {
        if (!t->hascolon) continue;
        printf("\n%s:", t->name);
        for (int i = 0; i < t->deps.n; i++) printf(" %s", t->deps.v[i]);
        putchar('\n');
        for (int i = 0; t->cmds && i < t->cmds->n; i++) printf("\t%s\n", t->cmds->v[i]);
    }
}

extern char **environ;
int main(int argc, char **argv) {
    prog = "make";
    List files = {0}, goals = {0}, args = {0};
    /* MAKEFLAGS first, then the command line */
    const char *mf = getenv("MAKEFLAGS");
    add(&args, "make");
    if (mf && *mf) {
        List l = {0};
        split(mf, &l);
        for (int i = 0; i < l.n; i++) {
            if (i == 0 && l.v[i][0] != '-' && !strchr(l.v[i], '=')) { char *x = xrealloc(NULL, strlen(l.v[i]) + 2); sprintf(x, "-%s", l.v[i]); add(&args, x); }
            else add(&args, l.v[i]);
        }
    }
    for (int i = 1; i < argc; i++) add(&args, argv[i]);
    int options = 1;
    for (int i = 1; i < args.n; i++) {
        char *a = args.v[i];
        if (options && !strcmp(a, "--")) { options = 0; continue; }
        if (options && a[0] == '-' && a[1]) {
            for (char *c = a + 1; *c; c++) {
                if (*c == 'f') { char *f = c[1] ? c + 1 : i + 1 < args.n ? args.v[++i] : NULL; if (!f) die(2, "-f needs a file"); add(&files, f); break; }
                switch (*c) {
                case 'e': eflag = 1; break; case 'i': iflag = 1; break; case 'k': kflag = 1; break; case 'n': nflag = 1; break;
                case 'p': pflag = 1; break; case 'q': qflag = 1; break; case 'r': rflag = 1; break; case 'S': kflag = 0; break;
                case 's': sflag = 1; break; case 't': tflag = 1; break;
                default: die(2, "usage: make [-einpqrst] [-f makefile]... [-k|-S] [macro=value]... [target...]");
                }
            }
        } else if (strchr(a, '=')) {
            char *eq = strchr(a, '='), *name = ndup(a, (size_t)(eq - a));
            size_t n = strlen(name);
            while (n && name[n - 1] == ':') name[--n] = 0;
            setmacro(name, eq + 1, O_CMDLINE, 0);
            setenv(name, eq + 1, 1);
        } else add(&goals, a);
    }
    char flags[16] = "-"; int k = 1;
    const struct { int on; char c; } all[] = {{eflag,'e'},{iflag,'i'},{kflag,'k'},{nflag,'n'},{qflag,'q'},{rflag,'r'},{sflag,'s'},{tflag,'t'}};
    for (int i = 0; i < 8; i++) if (all[i].on) flags[k++] = all[i].c;
    flags[k] = 0;
    setenv("MAKEFLAGS", k > 1 ? flags : "", 1);
    int save_e = eflag;
    Input in = {fmemopen((void *)default_rules, sizeof default_rules - 1, "r"), "(builtin)", 0, NULL};
    if (!rflag) { parse_stream(&in); for (Macro *m = macros; m; m = m->next) if (m->origin == O_FILE) m->origin = O_DEFAULT; }
    fclose(in.f);
    for (Target *t = targets; t; t = t->next) if (t->cmds) t->cmds->refs = -1;   /* built-in: may be replaced silently */
    first_target = NULL;
    for (char **e = environ; *e; e++) {
        char *eq = strchr(*e, '=');
        if (!eq) continue;
        char *name = ndup(*e, (size_t)(eq - *e));
        if (strcmp(name, "MAKEFLAGS") && strcmp(name, "SHELL")) setmacro(name, eq + 1, O_ENV, 0);
        free(name);
    }
    if (argv[0] && strchr(argv[0], '/')) { char real[PATH_MAX]; if (realpath(argv[0], real)) setmacro("MAKE", real, O_DEFAULT, 0); }
    eflag = save_e;
    if (!files.n) {
        if (!access("makefile", F_OK)) add(&files, "makefile");
        else if (!access("Makefile", F_OK)) add(&files, "Makefile");
    }
    for (int i = 0; i < files.n; i++) parse_file(files.v[i], 0);
    if (pflag) print_database();
    if (!goals.n) {
        if (!first_target) die(2, files.n ? "no target to make" : "no makefile and no target");
        add(&goals, first_target->name);
    }
    signal(SIGINT, interrupted); signal(SIGTERM, interrupted); signal(SIGHUP, interrupted); signal(SIGQUIT, interrupted);
    for (int i = 0; i < goals.n; i++) {
        did_something = 0;
        Target *t = target(goals.v[i]);
        if (make(t)) { failures_ = 1; if (!kflag) break; }
        else if (!did_something && !qflag && !sflag) printf(t->phony || !t->cmds ? "make: Nothing to be done for '%s'.\n" : "make: '%s' is up to date.\n", t->name);
    }
    fflush(stdout);
    return failures_ ? 2 : qflag && need_update ? 1 : 0;
}
