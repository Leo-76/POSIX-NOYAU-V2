/* Special and regular built-in utilities, aliases, functions and jobs. */
#include "sh.h"

typedef struct Def { char *name, *text; Node *body; struct Def *next; } Def;
static Def *aliases, *functions, *hashed;
static Def **lookup(Def **list, const char *name) {
    while (*list && strcmp((*list)->name, name)) list = &(*list)->next;
    return list;
}
static Def *define(Def **list, const char *name) {
    Def **p = lookup(list, name);
    if (!*p) { *p = xrealloc(NULL, sizeof **p); **p = (Def){xstrdup(name), NULL, NULL, NULL}; }
    return *p;
}
static int undefine(Def **list, const char *name) {
    Def **p = lookup(list, name), *d = *p;
    if (!d) return 0;
    *p = d->next; free(d->name); free(d->text); free(d);
    return 1;
}
const char *find_alias(const char *name) { Def *d = *lookup(&aliases, name); return d ? d->text : NULL; }
Node *find_function(const char *name) { Def *d = *lookup(&functions, name); return d ? d->body : NULL; }
void define_function(const char *name, Node *body) { define(&functions, name)->body = body; }
void remove_function(const char *name) { undefine(&functions, name); }

/* ---- jobs ---- */
static struct job { int id; pid_t pid; int done, status; char *text; struct job *next; } *jobs;
void add_job(pid_t pid, const char *text) {
    struct job **p = &jobs; int id = 1;
    while (*p) { id = (*p)->id + 1; p = &(*p)->next; }
    *p = xrealloc(NULL, sizeof **p);
    **p = (struct job){id, pid, 0, 0, xstrdup(text), NULL};
}
static void drop(struct job *j) {
    struct job **p = &jobs;
    while (*p != j) p = &(*p)->next;
    *p = j->next; free(j->text); free(j);
}
static int code_of(int st) { return WIFSIGNALED(st) ? 128 + WTERMSIG(st) : WIFSTOPPED(st) ? 128 + WSTOPSIG(st) : WEXITSTATUS(st); }
static void poll_jobs(void) {
    for (struct job *j = jobs; j; j = j->next) {
        int st;
        if (!j->done && waitpid(j->pid, &st, WNOHANG) == j->pid) j->done = 1, j->status = code_of(st);
    }
}
void reap_jobs(void) {
    poll_jobs();
    if (!sh.opt_m) return;
    for (struct job *j = jobs, *n; j; j = n) { n = j->next; if (j->done) { fprintf(stderr, "[%d] Done %s\n", j->id, j->text); drop(j); } }
}
static struct job *jobspec(const char *s) {
    if (!s || !strcmp(s, "%%") || !strcmp(s, "%+") || !strcmp(s, "%")) { struct job *j = jobs; while (j && j->next) j = j->next; return j; }
    for (struct job *j = jobs; j; j = j->next) {
        if (*s == '%') {
            if (isdigit((unsigned char)s[1]) ? j->id == atoi(s + 1) : !strncmp(j->text, s + 1, strlen(s + 1))) return j;
        } else if (j->pid == (pid_t)atol(s)) return j;
    }
    return NULL;
}

#define B(name) static int name(int argc, char **argv)
#define UNUSED (void)argc; (void)argv
static int err(const char *who, const char *msg, const char *what) {
    fprintf(stderr, "sh: %s: %s%s%s\n", who, msg, what ? ": " : "", what ? what : "");
    return 1;
}
B(b_true) { UNUSED; return 0; }
B(b_false) { UNUSED; return 1; }
B(b_echo) {                              /* XSI echo: escapes are interpreted, no options */
    for (int i = 1; i < argc; i++) {
        if (i > 1) putchar(' ');
        for (const char *p = argv[i]; *p; p++) {
            if (*p != '\\' || !p[1]) { putchar(*p); continue; }
            static const char from[] = "abfnrtv\\", to[] = "\a\b\f\n\r\t\v\\";
            const char *e = strchr(from, *++p);
            if (e) putchar(to[e - from]);
            else if (*p == 'c') return 0;
            else if (*p == '0') { int v = 0, k = 0; while (k < 3 && p[1] >= '0' && p[1] <= '7') v = v * 8 + *++p - '0', k++; putchar(v); }
            else { putchar('\\'); putchar(*p); }
        }
    }
    putchar('\n');
    return 0;
}
static int level(int argc, char **argv) {
    if (argc < 2) return 1;
    char *e; long n = strtol(argv[1], &e, 10);
    if (*e || n < 1) shell_error("%s: bad number", argv[0]);
    return n > sh.loops ? sh.loops : (int)n;
}
B(b_break) { if (sh.loops) sh.brk = level(argc, argv); return 0; }
B(b_continue) { if (sh.loops) sh.cont = level(argc, argv); return 0; }
B(b_return) {
    int st = argc > 1 ? atoi(argv[1]) & 255 : sh.status;
    if (!sh.funcs && !sh.dots) do_exit(st);
    sh.ret = 1;
    return st;
}
B(b_exit) { do_exit(argc > 1 ? atoi(argv[1]) & 255 : sh.status); return 0; }
B(b_shift) {
    int n = argc > 1 ? atoi(argv[1]) : 1;
    if (n < 0 || n > sh.npos) return err("shift", "can't shift that many", NULL);
    sh.pos += n; sh.npos -= n;
    return 0;
}
B(b_eval) {
    size_t n = 1;
    for (int i = 1; i < argc; i++) n += strlen(argv[i]) + 1;
    char *s = xrealloc(NULL, n), *o = s;
    for (int i = 1; i < argc; i++) o += sprintf(o, "%s%s", i > 1 ? " " : "", argv[i]);
    *o = 0;
    run_string(s);
    free(s);
    return sh.status;
}
B(b_dot) {
    if (argc < 2) shell_error(".: file name required");
    char *path = NULL;
    if (strchr(argv[1], '/')) path = xstrdup(argv[1]);
    else {
        const char *p = getvar("PATH");
        for (p = p ? p : "/usr/bin:/bin";; ) {
            size_t n = strcspn(p, ":");
            path = xrealloc(NULL, n + strlen(argv[1]) + 3);
            sprintf(path, "%.*s/%s", (int)(n ? n : 1), n ? p : ".", argv[1]);
            if (!access(path, R_OK)) break;
            free(path); path = NULL;
            if (!p[n]) break;
            p += n + 1;
        }
    }
    FILE *f = path ? fopen(path, "re") : NULL;
    if (!f) shell_error(".: %s: not found", argv[1]);
    free(path);
    sh.dots++;
    sh.status = 0;
    Parser *p = parser_file(f, 0);
    Node *n; int r;
    while ((r = parser_next(p, &n)) > 0) { run_node(n); if (sh.ret || sh.brk || sh.cont) break; }
    sh.dots--; sh.ret = 0;
    parser_free(p); fclose(f);
    if (r < 0) shell_error(".: syntax error");
    return sh.status;
}
B(b_exec) {
    int i = argc > 1 && !strcmp(argv[1], "--") ? 2 : 1;
    if (i >= argc) return 0;
    char **env = environment();
    char *path = find_in_path(argv[i]);
    fflush(NULL);
    if (path) execve(path, argv + i, env);
    fprintf(stderr, "sh: %s: %s\n", argv[i], path ? strerror(errno) : "not found");
    if (!sh.opt_i) do_exit(path ? 126 : 127);
    return 127;
}
static int declare(int argc, char **argv, int flag, const char *word) {
    int i = 1, st = 0;
    if (i < argc && !strcmp(argv[i], "-p")) i++;
    if (i >= argc) {
        for (Var *v = all_vars(); v; v = v->next)
            if (v->flags & flag) { printf("%s %s", word, v->name); if (v->value) { putchar('='); quote_print(v->value); } putchar('\n'); }
        return 0;
    }
    for (; i < argc; i++) {
        char *eq = strchr(argv[i], '=');
        if (eq) *eq = 0;
        const char *s = argv[i];
        int ok = *s && !isdigit((unsigned char)*s);
        for (; *s; s++) if (!isalnum((unsigned char)*s) && *s != '_') ok = 0;
        if (!ok) st = err(word, "bad variable name", argv[i]);
        else if (setvar(argv[i], eq ? eq + 1 : NULL, flag)) shell_error("%s: read-only", argv[i]);
    }
    return st;
}
B(b_export) { return declare(argc, argv, V_EXPORT, "export"); }
B(b_readonly) { return declare(argc, argv, V_READONLY, "readonly"); }
B(b_unset) {
    int fn = 0, i = 1, st = 0;
    for (; i < argc && argv[i][0] == '-'; i++) { if (!strcmp(argv[i], "-f")) fn = 1; else if (strcmp(argv[i], "-v")) break; }
    for (; i < argc; i++) {
        if (fn) remove_function(argv[i]);
        else {
            Var *v = findvar(argv[i]);
            if (v && (v->flags & V_READONLY)) st = err("unset", "read-only variable", argv[i]);
            else unsetvar(argv[i]);
        }
    }
    return st;
}
static const struct { char c; const char *name; int *flag; } options[] = {
    {'a', "allexport", &sh.opt_a}, {'b', "notify", &sh.opt_b}, {'C', "noclobber", &sh.opt_C}, {'e', "errexit", &sh.opt_e},
    {'f', "noglob", &sh.opt_f}, {'h', "hashall", &sh.opt_h}, {'m', "monitor", &sh.opt_m}, {'n', "noexec", &sh.opt_n},
    {'u', "nounset", &sh.opt_u}, {'v', "verbose", &sh.opt_v}, {'x', "xtrace", &sh.opt_x}};
B(b_set) {
    if (argc == 1) {
        for (Var *v = all_vars(); v; v = v->next) if (v->value) { printf("%s=", v->name); quote_print(v->value); putchar('\n'); }
        return 0;
    }
    int i = 1, operands = 0;
    for (; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "--")) { i++; operands = 1; break; }
        if ((*a != '-' && *a != '+') || !a[1]) break;
        int on = *a == '-';
        for (const char *c = a + 1; *c; c++) {
            int found = 0;
            if (*c == 'o') {
                const char *name = i + 1 < argc ? argv[++i] : NULL;
                if (!name) { for (int k = 0; k < 11; k++) printf(on ? "%-10s %s\n" : "set %so %s\n", on ? options[k].name : *options[k].flag ? "-" : "+", on ? (*options[k].flag ? "on" : "off") : options[k].name); return 0; }
                for (int k = 0; k < 11; k++) if (!strcmp(name, options[k].name)) *options[k].flag = on, found = 1;
                if (!found && strcmp(name, "ignoreeof") && strcmp(name, "nolog") && strcmp(name, "vi")) return err("set", "unknown option", name);
            } else {
                for (int k = 0; k < 11; k++) if (options[k].c == *c) *options[k].flag = on, found = 1;
                if (!found) return err("set", "unknown option", a);
            }
        }
    }
    if (operands || i < argc) {
        int n = argc - i;
        char **v = xrealloc(NULL, (size_t)(n + 1) * sizeof *v);
        for (int k = 0; k < n; k++) v[k] = xstrdup(argv[i + k]);
        v[n] = NULL;
        sh.pos = v; sh.npos = n;
    }
    return 0;
}
B(b_times) {
    UNUSED;
    struct tms t;
    times(&t);
    double hz = (double)sysconf(_SC_CLK_TCK);
    clock_t v[4] = {t.tms_utime, t.tms_stime, t.tms_cutime, t.tms_cstime};
    for (int i = 0; i < 4; i++) { double s = (double)v[i] / hz; printf("%dm%.6fs%c", (int)(s / 60), s - 60 * (int)(s / 60), i & 1 ? '\n' : ' '); }
    return 0;
}

static const struct { const char *name; int num; } signals[] = {
#define S(x) {#x, SIG##x}
    {"EXIT", 0}, S(HUP), S(INT), S(QUIT), S(ILL), S(TRAP), S(ABRT), S(BUS), S(FPE), S(KILL), S(USR1), S(SEGV), S(USR2), S(PIPE), S(ALRM), S(TERM),
    S(CHLD), S(CONT), S(STOP), S(TSTP), S(TTIN), S(TTOU), S(URG), S(XCPU), S(XFSZ), S(VTALRM), S(PROF), S(WINCH), S(SYS)};
#define NSIGNAMES (int)(sizeof signals / sizeof *signals)
static int signum(const char *s) {
    if (isdigit((unsigned char)*s)) { int n = atoi(s); return n >= 0 && n < NSIG ? n : -1; }
    if (!strncasecmp(s, "SIG", 3)) s += 3;
    for (int i = 0; i < NSIGNAMES; i++) if (!strcasecmp(s, signals[i].name)) return signals[i].num;
    return -1;
}
static void note_signal(int s) { sig_pending[s] = 1; }
B(b_trap) {
    int i = argc > 1 && !strcmp(argv[1], "--") ? 2 : 1;
    if (i >= argc || (!strcmp(argv[i], "-p") && i + 1 >= argc)) {
        for (int k = 0; k < NSIGNAMES; k++) {
            const char *t = sh.trap[signals[k].num];
            if (t) { fputs("trap -- ", stdout); quote_print(t); printf(" %s\n", signals[k].name); }
        }
        return 0;
    }
    const char *action = argv[i];
    if (isdigit((unsigned char)*action)) action = "-"; else i++;
    int st = 0;
    for (; i < argc; i++) {
        int s = signum(argv[i]);
        if (s < 0) { st = err("trap", "bad signal", argv[i]); continue; }
        free(sh.trap[s]);
        sh.trap[s] = strcmp(action, "-") ? xstrdup(action) : NULL;
        if (s && s != SIGKILL && s != SIGSTOP) {
            struct sigaction a;
            memset(&a, 0, sizeof a);
            a.sa_handler = !sh.trap[s] ? SIG_DFL : *sh.trap[s] ? note_signal : SIG_IGN;
            sigaction(s, &a, NULL);
        }
    }
    return st;
}
B(b_cd) {
    int physical = 0, i = 1;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (!strcmp(argv[i], "--")) { i++; break; }
        physical = strchr(argv[i], 'P') != NULL;
    }
    const char *dir = i < argc ? argv[i] : getvar("HOME");
    int print = 0;
    if (!dir || !*dir) return err("cd", "no directory", NULL);
    if (!strcmp(dir, "-")) { dir = getvar("OLDPWD"); print = 1; if (!dir) return err("cd", "OLDPWD not set", NULL); }
    char *target = xstrdup(dir);
    const char *cdpath = getvar("CDPATH");
    if (cdpath && *dir != '/' && strcmp(dir, ".") && strcmp(dir, "..") && strncmp(dir, "./", 2) && strncmp(dir, "../", 3)) {
        for (const char *p = cdpath;;) {
            size_t n = strcspn(p, ":");
            char *c = xrealloc(NULL, n + strlen(dir) + 3);
            sprintf(c, "%.*s%s%s", (int)n, p, n ? "/" : "./", dir);
            struct stat st;
            if (!stat(c, &st) && S_ISDIR(st.st_mode)) { free(target); target = c; if (n) print = 1; break; }
            free(c);
            if (!p[n]) break;
            p += n + 1;
        }
    }
    const char *old = getvar("PWD");
    char cwd[PATH_MAX], logical[2 * PATH_MAX] = "";
    if (!physical) {                           /* resolve . and .. textually */
        if (*target != '/') snprintf(logical, sizeof logical, "%s/%s", old ? old : getcwd(cwd, sizeof cwd) ? cwd : "", target);
        else snprintf(logical, sizeof logical, "%s", target);
        char out[2 * PATH_MAX] = ""; size_t len = 0;
        for (char *t = strtok(logical, "/"); t; t = strtok(NULL, "/")) {
            if (!strcmp(t, ".")) continue;
            if (!strcmp(t, "..")) { while (len && out[--len] != '/') {} out[len] = 0; continue; }
            len += (size_t)snprintf(out + len, sizeof out - len, "/%s", t);
        }
        strcpy(logical, len ? out : "/");
    }
    if (chdir(physical ? target : logical)) { int e = errno; free(target); return err("cd", strerror(e), dir); }
    if (old) setvar("OLDPWD", old, 0);
    if (physical && !getcwd(logical, sizeof logical)) logical[0] = 0;
    setvar("PWD", logical, 0);
    if (print) puts(logical);
    free(target);
    return 0;
}
B(b_pwd) {
    int physical = argc > 1 && strchr(argv[1], 'P');
    char cwd[PATH_MAX];
    const char *p = getvar("PWD");
    if (!physical && p && *p == '/') { puts(p); return 0; }
    if (!getcwd(cwd, sizeof cwd)) return err("pwd", strerror(errno), NULL);
    puts(cwd);
    return 0;
}
B(b_read) {
    int raw = 0, i = 1;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (!strcmp(argv[i], "--")) { i++; break; }
        if (strcmp(argv[i], "-r")) return err("read", "unknown option", argv[i]);
        raw = 1;
    }
    if (i >= argc) return err("read", "variable name required", NULL);
    char *line = NULL, *esc = NULL; size_t n = 0, cap = 0;
    int c = 0, eof = 0;
    fflush(stdout);
    for (;;) {
        unsigned char ch;
        ssize_t r = read(0, &ch, 1);
        if (r < 0 && errno == EINTR) { run_traps(); continue; }
        if (r <= 0) { eof = 1; break; }
        c = ch;
        if (n + 2 > cap) { line = xrealloc(line, cap = cap * 2 + 64); esc = xrealloc(esc, cap); }
        if (c == '\\' && !raw) {
            if (read(0, &ch, 1) != 1) { eof = 1; break; }
            if (ch != '\n') { line[n] = (char)ch; esc[n++] = 1; }
            continue;
        }
        if (c == '\n') break;
        if (c) { line[n] = (char)c; esc[n++] = 0; }
    }
    if (!line) { line = xrealloc(NULL, 2); esc = xrealloc(NULL, 2); }
    line[n] = 0;
    const char *ifs = getvar("IFS");
    if (!ifs) ifs = " \t\n";
#define SEP(k) (!esc[k] && strchr(ifs, line[k]))
#define BLANK(k) (SEP(k) && isspace((unsigned char)line[k]))
    size_t at = 0;
    while (at < n && BLANK(at)) at++;
    for (; i < argc; i++) {
        size_t start = at, end;
        if (i < argc - 1) {
            while (at < n && !SEP(at)) at++;
            end = at;
            while (at < n && BLANK(at)) at++;
            if (at < n && SEP(at) && !BLANK(at)) { at++; while (at < n && BLANK(at)) at++; }
        } else {                                 /* the last name takes the rest */
            end = n;
            while (end > start && BLANK(end - 1)) end--;
            if (end > start && SEP(end - 1)) {   /* one trailing delimiter after a single field is dropped */
                int others = 0;
                for (size_t k = start; k + 1 < end; k++) if (SEP(k)) others = 1;
                if (!others) { end--; while (end > start && BLANK(end - 1)) end--; }
            }
            at = n;
        }
        char save = line[end];
        line[end] = 0;
        if (setvar(argv[i], line + start, 0)) { free(line); free(esc); return 2; }
        line[end] = save;
    }
    free(line); free(esc);
    return eof;
}
B(b_umask) {
    int symbolic = 0, i = 1;
    if (i < argc && !strcmp(argv[i], "-S")) symbolic = 1, i++;
    mode_t m = umask(0); umask(m);
    if (i >= argc) {
        if (!symbolic) printf("%04o\n", (unsigned)m);
        else {
            mode_t a = ~m & 0777;
            for (int k = 0; k < 3; k++) {
                int v = a >> (6 - 3 * k) & 7;
                printf("%c=%s%s%s%s", "ugo"[k], v & 4 ? "r" : "", v & 2 ? "w" : "", v & 1 ? "x" : "", k < 2 ? "," : "\n");
            }
        }
        return 0;
    }
    const char *s = argv[i];
    char *e; long v = strtol(s, &e, 8);
    if (*s && !*e) { if (v < 0 || v > 0777) return err("umask", "invalid mask", s); umask((mode_t)v); return 0; }
    mode_t allow = ~m & 0777;
    while (*s) {
        mode_t who = 0;
        for (; *s && strchr("ugoa", *s); s++) who |= *s == 'u' ? 0700 : *s == 'g' ? 070 : *s == 'o' ? 7 : 0777;
        if (!who) who = 0777;
        if (!*s || !strchr("+-=", *s)) return err("umask", "invalid mask", argv[i]);
        while (*s && strchr("+-=", *s)) {
            char op = *s++; mode_t bits = 0;
            for (; *s && strchr("rwx", *s); s++) bits |= *s == 'r' ? 0444 : *s == 'w' ? 0222 : 0111;
            bits &= who;
            if (op == '+') allow |= bits; else if (op == '-') allow &= ~bits; else allow = (allow & ~who) | bits;
        }
        if (*s == ',') s++; else if (*s) return err("umask", "invalid mask", argv[i]);
    }
    umask(~allow & 0777);
    return 0;
}
B(b_wait) {
    if (argc == 1) {
        for (struct job *j = jobs, *n; j; j = n) {
            n = j->next;
            int st;
            while (!j->done && waitpid(j->pid, &st, 0) < 0) { if (errno != EINTR) break; run_traps(); }
            drop(j);
        }
        return 0;
    }
    int r = 0;
    for (int i = 1; i < argc; i++) {
        struct job *j = jobspec(argv[i]);
        if (!j) { r = 127; continue; }
        if (!j->done) {
            int st;
            pid_t w;
            while ((w = waitpid(j->pid, &st, 0)) < 0 && errno == EINTR) run_traps();
            j->status = w == j->pid ? code_of(st) : 127;
        }
        r = j->status;
        drop(j);
    }
    return r;
}
B(b_jobs) {
    int pids = argc > 1 && !strcmp(argv[1], "-p");
    int lng = argc > 1 && !strcmp(argv[1], "-l");
    poll_jobs();
    for (struct job *j = jobs, *n; j; j = n) {
        n = j->next;
        if (pids) printf("%ld\n", (long)j->pid);
        else {
            printf("[%d] ", j->id);
            if (lng) printf("%ld ", (long)j->pid);
            printf("%s %s\n", j->done ? "Done" : "Running", j->text);
        }
        if (j->done) drop(j);
    }
    return 0;
}
static int resume(int argc, char **argv, int fg) {
    if (!sh.opt_m) return err(argv[0], "no job control", NULL);
    struct job *j = jobspec(argc > 1 ? argv[1] : NULL);
    if (!j) return err(argv[0], "no such job", NULL);
    printf("[%d] %s\n", j->id, j->text);
    fflush(stdout);
    if (fg) tcsetpgrp(0, getpgid(j->pid));
    kill(-getpgid(j->pid), SIGCONT);
    if (!fg) return 0;
    int st = 0;
    while (waitpid(j->pid, &st, WUNTRACED) < 0 && errno == EINTR) {}
    tcsetpgrp(0, getpgrp());
    if (!WIFSTOPPED(st)) drop(j);
    return code_of(st);
}
B(b_fg) { return resume(argc, argv, 1); }
B(b_bg) { return resume(argc, argv, 0); }
B(b_kill) {
    int sig = SIGTERM, i = 1, st = 0;
    if (argc > 1 && !strcmp(argv[1], "-l")) {
        if (argc > 2) { int v = atoi(argv[2]); if (v > 128) v -= 128; for (int k = 1; k < NSIGNAMES; k++) if (signals[k].num == v) { puts(signals[k].name); return 0; } return err("kill", "unknown signal", argv[2]); }
        for (int k = 1; k < NSIGNAMES; k++) printf("%s%c", signals[k].name, k == NSIGNAMES - 1 ? '\n' : ' ');
        return 0;
    }
    if (argc > 2 && !strcmp(argv[1], "-s")) sig = signum(argv[2]), i = 3;
    else if (argc > 1 && argv[1][0] == '-' && strcmp(argv[1], "--")) sig = signum(argv[1] + 1), i = 2;
    if (sig < 0) return err("kill", "unknown signal", NULL);
    if (i < argc && !strcmp(argv[i], "--")) i++;
    if (i >= argc) return err("kill", "usage", NULL);
    for (; i < argc; i++) {
        pid_t p;
        if (*argv[i] == '%') { struct job *j = jobspec(argv[i]); if (!j) { st = err("kill", "no such job", argv[i]); continue; } p = sh.opt_m ? -getpgid(j->pid) : j->pid; }
        else { char *e; p = (pid_t)strtol(argv[i], &e, 10); if (*e || !*argv[i]) { st = err("kill", "bad process ID", argv[i]); continue; } }
        if (kill(p, sig)) st = err("kill", strerror(errno), argv[i]);
    }
    return st;
}
B(b_alias) {
    int st = 0;
    if (argc == 1) { for (Def *d = aliases; d; d = d->next) { printf("%s=", d->name); quote_print(d->text); putchar('\n'); } return 0; }
    for (int i = 1; i < argc; i++) {
        char *eq = strchr(argv[i], '=');
        if (eq && eq != argv[i]) {
            *eq = 0;
            Def *d = define(&aliases, argv[i]);
            free(d->text); d->text = xstrdup(eq + 1);
        } else {
            const char *v = find_alias(argv[i]);
            if (v) { printf("%s=", argv[i]); quote_print(v); putchar('\n'); }
            else st = err("alias", "not found", argv[i]);
        }
    }
    return st;
}
B(b_unalias) {
    int st = 0;
    if (argc > 1 && !strcmp(argv[1], "-a")) { while (aliases) undefine(&aliases, aliases->name); return 0; }
    for (int i = 1; i < argc; i++) if (!undefine(&aliases, argv[i])) st = err("unalias", "not found", argv[i]);
    return st;
}
B(b_getopts) {
    static int off = 1, last;
    if (argc < 3) return err("getopts", "usage: getopts optstring name [arg...]", NULL);
    const char *spec = argv[1], *name = argv[2];
    char **av = argc > 3 ? argv + 3 : sh.pos;
    int ac = argc > 3 ? argc - 3 : sh.npos;
    const char *s = getvar("OPTIND");
    int ind = s ? atoi(s) : 1;
    if (ind != last) off = 1;
    if (ind < 1) ind = 1;
    char num[24], opt[2] = "?";
    int silent = *spec == ':', done = 0;
    unsetvar("OPTARG");
    if (ind > ac || av[ind - 1][0] != '-' || !av[ind - 1][1]) done = 1;
    else if (!strcmp(av[ind - 1], "--")) done = 1, ind++;
    else {
        const char *a = av[ind - 1];
        if (off >= (int)strlen(a)) off = 1;
        int c = a[off++];
        const char *p = c == ':' ? NULL : strchr(spec, c);
        opt[0] = (char)c;
        if (!a[off]) ind++, off = 1;
        if (!p) {
            char o[2] = {(char)c, 0};
            if (silent) setvar("OPTARG", o, 0); else fprintf(stderr, "sh: illegal option -- %c\n", c);
            opt[0] = '?';
        } else if (p[1] == ':') {
            if (off > 1) { setvar("OPTARG", a + off, 0); ind++; off = 1; }
            else if (ind <= ac) { setvar("OPTARG", av[ind - 1], 0); ind++; }
            else {
                char o[2] = {(char)c, 0};
                if (silent) { setvar("OPTARG", o, 0); opt[0] = ':'; }
                else { fprintf(stderr, "sh: option requires an argument -- %c\n", c); opt[0] = '?'; }
            }
        }
    }
    snprintf(num, sizeof num, "%d", ind);
    setvar("OPTIND", num, 0);
    last = ind;
    if (setvar(name, done ? "?" : opt, 0)) return 2;
    return done;
}
static int is_reserved(const char *s) {
    static const char *const r[] = {"!", "{", "}", "case", "do", "done", "elif", "else", "esac", "fi", "for", "if", "in", "then", "until", "while"};
    for (int i = 0; i < 16; i++) if (!strcmp(s, r[i])) return 1;
    return 0;
}
static int describe(const char *who, const char *name, int verbose) {
    int special;
    const char *a = find_alias(name);
    if (a) { if (verbose) printf("%s is an alias for %s\n", name, a); else { printf("alias %s=", name); quote_print(a); putchar('\n'); } return 0; }
    if (is_reserved(name)) { if (verbose) printf("%s is a shell keyword\n", name); else puts(name); return 0; }
    if (find_builtin(name, &special) && special) { if (verbose) printf("%s is a special shell builtin\n", name); else puts(name); return 0; }
    if (find_function(name)) { if (verbose) printf("%s is a function\n", name); else puts(name); return 0; }
    if (find_builtin(name, &special)) { if (verbose) printf("%s is a shell builtin\n", name); else puts(name); return 0; }
    char *p = find_in_path(name);
    struct stat st;
    if (p && !stat(p, &st)) { if (verbose) printf("%s is %s\n", name, p); else puts(p); free(p); return 0; }
    free(p);
    (void)who;
    if (verbose) printf("%s: not found\n", name);
    return 127;
}
B(b_type) { int st = 0; for (int i = 1; i < argc; i++) if (describe("type", argv[i], 1)) st = 127; return st; }
B(b_command) {
    int i = 1, v = 0, V = 0, p = 0;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (!strcmp(argv[i], "--")) { i++; break; }
        for (const char *c = argv[i] + 1; *c; c++) { if (*c == 'v') v = 1; else if (*c == 'V') V = 1; else if (*c == 'p') p = 1; }
    }
    if (v || V) { int st = 0; for (; i < argc; i++) if (describe("command", argv[i], V)) st = 127; return st; }
    if (i >= argc) return 0;
    int special;
    Builtin b = find_builtin(argv[i], &special);
    if (b) return b(argc - i, argv + i);
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) return err("command", "cannot fork", NULL);
    if (!pid) {
        if (p) setvar("PATH", "/usr/bin:/bin", 0);
        char **env = environment(), *path = find_in_path(argv[i]);
        if (path) execve(path, argv + i, env);
        fprintf(stderr, "sh: %s: %s\n", argv[i], path ? strerror(errno) : "not found");
        _exit(path ? 126 : 127);
    }
    int st;
    while (waitpid(pid, &st, 0) < 0) if (errno != EINTR) return 127;
    return code_of(st);
}
B(b_hash) {
    if (argc > 1 && !strcmp(argv[1], "-r")) { while (hashed) undefine(&hashed, hashed->name); return 0; }
    if (argc == 1) { for (Def *d = hashed; d; d = d->next) puts(d->text); return 0; }
    int st = 0;
    for (int i = 1; i < argc; i++) {
        char *p = find_in_path(argv[i]);
        if (!p) { st = err("hash", "not found", argv[i]); continue; }
        Def *d = define(&hashed, argv[i]);
        free(d->text); d->text = p;
    }
    return st;
}
B(b_ulimit) {
    static const struct { char c; int res; int unit; } r[] = {{'f', RLIMIT_FSIZE, 512}, {'c', RLIMIT_CORE, 512}, {'d', RLIMIT_DATA, 1024},
        {'n', RLIMIT_NOFILE, 1}, {'s', RLIMIT_STACK, 1024}, {'t', RLIMIT_CPU, 1}, {'v', RLIMIT_AS, 1024}};
    int hard = 0, soft = 0, all = 0, which = 0, i = 1;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++)
        for (const char *c = argv[i] + 1; *c; c++) {
            if (*c == 'H') hard = 1; else if (*c == 'S') soft = 1; else if (*c == 'a') all = 1;
            else { int k = 0; while (k < 7 && r[k].c != *c) k++; if (k == 7) return err("ulimit", "unknown option", argv[i]); which = k; }
        }
    for (int k = all ? 0 : which; k <= (all ? 6 : which); k++) {
        struct rlimit l;
        if (getrlimit(r[k].res, &l)) return err("ulimit", strerror(errno), NULL);
        if (i >= argc || all) {
            rlim_t v = hard ? l.rlim_max : l.rlim_cur;
            if (all) printf("-%c ", r[k].c);
            if (v == RLIM_INFINITY) puts("unlimited"); else printf("%llu\n", (unsigned long long)(v / (rlim_t)r[k].unit));
        } else {
            rlim_t v = strcmp(argv[i], "unlimited") ? (rlim_t)strtoull(argv[i], NULL, 10) * (rlim_t)r[k].unit : RLIM_INFINITY;
            if (!hard && !soft) hard = soft = 1;
            if (soft) l.rlim_cur = v;
            if (hard) l.rlim_max = v;
            if (setrlimit(r[k].res, &l)) return err("ulimit", strerror(errno), NULL);
        }
    }
    return 0;
}

static const struct { const char *name; Builtin fn; int special; } table[] = {
    {":", b_true, 1}, {".", b_dot, 1}, {"break", b_break, 1}, {"continue", b_continue, 1}, {"eval", b_eval, 1}, {"exec", b_exec, 1},
    {"exit", b_exit, 1}, {"export", b_export, 1}, {"readonly", b_readonly, 1}, {"return", b_return, 1}, {"set", b_set, 1},
    {"shift", b_shift, 1}, {"times", b_times, 1}, {"trap", b_trap, 1}, {"unset", b_unset, 1},
    {"echo", b_echo, 0}, {"true", b_true, 0}, {"false", b_false, 0}, {"cd", b_cd, 0}, {"pwd", b_pwd, 0}, {"read", b_read, 0}, {"umask", b_umask, 0},
    {"wait", b_wait, 0}, {"jobs", b_jobs, 0}, {"fg", b_fg, 0}, {"bg", b_bg, 0}, {"kill", b_kill, 0}, {"alias", b_alias, 0},
    {"unalias", b_unalias, 0}, {"getopts", b_getopts, 0}, {"type", b_type, 0}, {"command", b_command, 0}, {"hash", b_hash, 0},
    {"ulimit", b_ulimit, 0}};
Builtin find_builtin(const char *name, int *special) {
    *special = 0;
    for (unsigned i = 0; i < sizeof table / sizeof *table; i++)
        if (!strcmp(name, table[i].name)) { *special = table[i].special; return table[i].fn; }
    return NULL;
}
