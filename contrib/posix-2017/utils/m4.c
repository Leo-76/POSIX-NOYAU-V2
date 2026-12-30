/* m4: macro processor. Input and rescanned text form a stack of pushed-back characters. */
#include "common.h"
#include <regex.h>

typedef struct { char *s; size_t n, cap; } Text;
static void putch(Text *t, int c) {
    if (t->n + 2 > t->cap) t->s = xrealloc(t->s, t->cap = t->cap * 2 + 64);
    t->s[t->n++] = (char)c; t->s[t->n] = 0;
}
static void puts_(Text *t, const char *s) { while (*s) putch(t, *s++); }

/* a definition: macro text, or a builtin when fn >= 0; stacked for pushdef */
typedef struct Def { char *text; int fn; int traced; struct Def *below; } Def;
typedef struct Sym { char *name; Def *def; struct Sym *next; } Sym;
#define NHASH 1024
static Sym *table[NHASH];
static Sym *symbol(const char *name, int create) {
    unsigned h = 5381;
    for (const char *p = name; *p; p++) h = h * 33 + (unsigned char)*p;
    for (Sym *s = table[h % NHASH]; s; s = s->next) if (!strcmp(s->name, name)) return s;
    if (!create) return NULL;
    Sym *s = xrealloc(NULL, sizeof *s);
    *s = (Sym){xstrdup(name), NULL, table[h % NHASH]};
    return table[h % NHASH] = s;
}
static void define(const char *name, const char *text, int fn, int push) {
    Sym *s = symbol(name, 1);
    Def *d = xrealloc(NULL, sizeof *d);
    *d = (Def){xstrdup(text), fn, 0, NULL};
    if (s->def) {
        if (push) d->below = s->def;
        else { d->below = s->def->below; d->traced = s->def->traced; free(s->def->text); free(s->def); }
    }
    s->def = d;
}
static void undefine(const char *name, int all) {
    Sym *s = symbol(name, 0);
    while (s && s->def) { Def *d = s->def; s->def = d->below; free(d->text); free(d); if (!all) break; }
}

/* ---- input ---- */
static Text pushed;                              /* pushed-back text, reversed */
static FILE *in;
static char *wraps[64]; static int nwraps;
static char **filenames; static int nfiles, curfile;
static FILE *stack[64]; static int depth_in;      /* included files */
static int status_code;
static int next_file(void) {
    if (in && in != stdin) fclose(in);
    in = NULL;
    if (depth_in) { in = stack[--depth_in]; return 1; }
    while (curfile < nfiles) {
        const char *n = filenames[curfile++];
        in = strcmp(n, "-") ? fopen(n, "r") : stdin;
        if (in) return 1;
        warn(n);
        status_code = 1;
    }
    return 0;
}
static void push_string(const char *s) {
    size_t n = strlen(s);
    while (n) putch(&pushed, s[--n]);
}
static int get(void) {
    for (;;) {
        if (pushed.n) return (unsigned char)pushed.s[--pushed.n];
        if (in) {
            int c = getc(in);
            if (c != EOF) return c;
        }
        if (!next_file()) return EOF;
    }
}
static void unget(int c) { if (c != EOF) putch(&pushed, c); }
/* does the input continue with s? consumes it if so */
static int match(int first, const char *s) {
    if (!*s || first != (unsigned char)*s) return 0;
    char got[64]; int n = 0;
    for (const char *p = s + 1; *p && n < 63; p++) {
        int c = get();
        if (c != (unsigned char)*p) { unget(c); while (n) unget((unsigned char)got[--n]); return 0; }
        got[n++] = (char)c;
    }
    return 1;
}

/* ---- output and diversions ---- */
static Text diversions[10];
static int divnum;
static Text *collect;                             /* argument being gathered */
static void emit(int c) {
    if (collect) putch(collect, c);
    else if (divnum == 0) putchar(c);
    else if (divnum > 0 && divnum < 10) putch(&diversions[divnum], c);
}
static void emits(const char *s) { while (*s) emit((unsigned char)*s++); }
static void undivert(int n) {
    if (n <= 0 || n > 9 || n == divnum || !diversions[n].n) return;
    Text t = diversions[n];
    memset(&diversions[n], 0, sizeof t);
    for (size_t i = 0; i < t.n; i++) emit((unsigned char)t.s[i]);
    free(t.s);
}

static char lquote[32] = "`", rquote[32] = "'", bcomment[32] = "#", ecomment[32] = "\n";

/* ---- eval ---- */
static const char *ep;
static int eval_error;
static void espace(void) { while (isspace((unsigned char)*ep)) ep++; }
static int eop(const char *o) {
    espace();
    size_t n = strlen(o);
    if (strncmp(ep, o, n)) return 0;
    char c = ep[n];
    if (n == 1 && ((strchr("<>=!", *o) && c == '=') || (strchr("&|<>*", *o) && c == *o))) return 0;
    ep += n;
    return 1;
}
static long long ebin(int level);
static long long eunary(void) {
    espace();
    if (*ep == '-') { ep++; return (long long)(0 - (unsigned long long)eunary()); }
    if (*ep == '+') { ep++; return eunary(); }
    if (*ep == '!' && ep[1] != '=') { ep++; return !eunary(); }
    if (*ep == '~') { ep++; return ~eunary(); }
    long long v = 0;
    if (*ep == '(') { ep++; v = ebin(0); if (!eop(")")) eval_error = 1; }
    else if (isdigit((unsigned char)*ep)) { char *e; v = (long long)strtoull(ep, &e, 0); ep = e; }
    else eval_error = 1;
    espace();
    if (eop("**")) {
        long long x = eunary(), r = 1;
        if (x < 0) eval_error = 1;
        for (; x > 0 && !eval_error; x >>= 1) { if (x & 1) r = (long long)((unsigned long long)r * (unsigned long long)v); v = (long long)((unsigned long long)v * (unsigned long long)v); }
        v = r;
    }
    return v;
}
static long long ebin(int level) {
    static const char *const ops[][5] = {{"||"}, {"&&"}, {"|"}, {"^"}, {"&"}, {"==", "!="}, {"<=", ">=", "<", ">"}, {"<<", ">>"}, {"+", "-"}, {"*", "/", "%"}};
    if (level == 10) return eunary();
    long long a = ebin(level + 1);
    for (;;) {
        int k = 0;
        for (; k < 5 && ops[level][k]; k++) if (eop(ops[level][k])) break;
        if (k == 5 || !ops[level][k]) return a;
        const char *o = ops[level][k];
        long long b = ebin(level + 1);
        unsigned long long ua = (unsigned long long)a, ub = (unsigned long long)b;
        if (!strcmp(o, "||")) a = a || b; else if (!strcmp(o, "&&")) a = a && b;
        else if (!strcmp(o, "|")) a |= b; else if (!strcmp(o, "^")) a ^= b; else if (!strcmp(o, "&")) a &= b;
        else if (!strcmp(o, "==")) a = a == b; else if (!strcmp(o, "!=")) a = a != b;
        else if (!strcmp(o, "<=")) a = a <= b; else if (!strcmp(o, ">=")) a = a >= b; else if (!strcmp(o, "<")) a = a < b; else if (!strcmp(o, ">")) a = a > b;
        else if (!strcmp(o, "<<")) a = (long long)(ua << (ub & 63)); else if (!strcmp(o, ">>")) a >>= ub & 63;
        else if (!strcmp(o, "+")) a = (long long)(ua + ub); else if (!strcmp(o, "-")) a = (long long)(ua - ub); else if (!strcmp(o, "*")) a = (long long)(ua * ub);
        else if (!b) eval_error = 1, a = 0;
        else if (b == -1) a = *o == '/' ? (long long)(0 - ua) : 0;
        else a = *o == '/' ? a / b : a % b;
    }
}

/* ---- builtins ---- */
enum { B_DEFINE, B_UNDEFINE, B_DEFN, B_PUSHDEF, B_POPDEF, B_IFDEF, B_IFELSE, B_SHIFT, B_CHANGEQUOTE, B_CHANGECOM, B_INCR, B_DECR, B_EVAL,
       B_LEN, B_INDEX, B_SUBSTR, B_TRANSLIT, B_INCLUDE, B_SINCLUDE, B_DIVERT, B_UNDIVERT, B_DIVNUM, B_DNL, B_SYSCMD, B_SYSVAL,
       B_MKSTEMP, B_M4EXIT, B_M4WRAP, B_ERRPRINT, B_DUMPDEF, B_TRACEON, B_TRACEOFF };
static const char *const names[] = {"define", "undefine", "defn", "pushdef", "popdef", "ifdef", "ifelse", "shift", "changequote", "changecom",
    "incr", "decr", "eval", "len", "index", "substr", "translit", "include", "sinclude", "divert", "undivert", "divnum", "dnl", "syscmd",
    "sysval", "mkstemp", "m4exit", "m4wrap", "errprint", "dumpdef", "traceon", "traceoff"};
static int sysval;
static void number_out(long long v) { char b[24]; snprintf(b, sizeof b, "%lld", v); push_string(b); }
static void quoted_push(const char *s) { push_string(rquote); push_string(s); push_string(lquote); }
static void flush_all(void) {
    divnum = 0; collect = NULL;
    for (int i = 1; i < 10; i++) undivert(i);
}
/* argv[0] is the macro name; argc counts it */
static void builtin(int fn, int argc, char **argv) {
#define ARG(i) ((i) < argc ? argv[i] : "")
    /* most builtins do nothing when used without parentheses */
    if (argc == 1 && fn != B_DNL && fn != B_DIVNUM && fn != B_SYSVAL && fn != B_DIVERT && fn != B_UNDIVERT && fn != B_CHANGEQUOTE &&
        fn != B_CHANGECOM && fn != B_M4EXIT && fn != B_DUMPDEF && fn != B_TRACEON && fn != B_TRACEOFF && fn != B_SHIFT) { quoted_push(argv[0]); return; }
    switch (fn) {
    case B_DEFINE: case B_PUSHDEF: {
        const char *t = ARG(2);
        int b = -1;
        if (*t == '\001') b = atoi(t + 1), t = "";           /* result of defn on a builtin */
        define(ARG(1), t, b, fn == B_PUSHDEF);
        break;
    }
    case B_UNDEFINE: case B_POPDEF: for (int i = 1; i < argc; i++) undefine(argv[i], fn == B_UNDEFINE); break;
    case B_DEFN:
        for (int i = argc - 1; i > 0; i--) {
            Sym *s = symbol(argv[i], 0);
            if (!s || !s->def) continue;
            if (s->def->fn >= 0) { char b[16]; snprintf(b, sizeof b, "\001%d", s->def->fn); push_string(b); }
            else quoted_push(s->def->text);
        }
        break;
    case B_IFDEF: { Sym *s = symbol(ARG(1), 0); push_string(s && s->def ? ARG(2) : ARG(3)); break; }
    case B_IFELSE: {
        int i = 1, n = argc - 1;
        if (n < 3) break;
        for (;;) {
            if (!strcmp(ARG(i), ARG(i + 1))) { push_string(ARG(i + 2)); break; }
            if (n <= 3) break;
            if (n <= 5) { push_string(ARG(i + 3)); break; }
            i += 3; n -= 3;
        }
        break;
    }
    case B_SHIFT:
        for (int i = argc - 1; i > 1; i--) { quoted_push(argv[i]); if (i > 2) push_string(","); }
        break;
    case B_CHANGEQUOTE:
        snprintf(lquote, sizeof lquote, "%s", argc > 1 && *argv[1] ? argv[1] : "`");
        snprintf(rquote, sizeof rquote, "%s", argc > 2 && *argv[2] ? argv[2] : "'");
        break;
    case B_CHANGECOM:
        snprintf(bcomment, sizeof bcomment, "%s", ARG(1));
        snprintf(ecomment, sizeof ecomment, "%s", argc > 2 && *argv[2] ? argv[2] : "\n");
        break;
    case B_INCR: number_out(strtoll(ARG(1), NULL, 10) + 1); break;
    case B_DECR: number_out(strtoll(ARG(1), NULL, 10) - 1); break;
    case B_EVAL: {
        ep = ARG(1); eval_error = 0;
        long long v = ebin(0);
        espace();
        if (eval_error || *ep) { fprintf(stderr, "m4: bad expression in eval: %s\n", ARG(1)); status_code = 1; break; }
        int radix = argc > 2 && *argv[2] ? atoi(argv[2]) : 10, width = argc > 3 ? atoi(argv[3]) : 0;
        if (radix < 2 || radix > 36) { fputs("m4: bad radix\n", stderr); status_code = 1; break; }
        char digits[80]; int n = 0;
        unsigned long long u = v < 0 ? 0 - (unsigned long long)v : (unsigned long long)v;
        do digits[n++] = "0123456789abcdefghijklmnopqrstuvwxyz"[u % (unsigned)radix]; while ((u /= (unsigned)radix));
        Text t = {0};
        if (v < 0) putch(&t, '-');
        for (int k = n; k < width; k++) putch(&t, '0');
        while (n) putch(&t, digits[--n]);
        push_string(t.s); free(t.s);
        break;
    }
    case B_LEN: number_out((long long)strlen(ARG(1))); break;
    case B_INDEX: { const char *h = ARG(1), *f = strstr(h, ARG(2)); number_out(f ? f - h : -1); break; }
    case B_SUBSTR: {
        const char *s = ARG(1);
        long long len = (long long)strlen(s), from = strtoll(ARG(2), NULL, 10), count = argc > 3 ? strtoll(argv[3], NULL, 10) : len;
        if (from < 0 || from >= len || count <= 0) break;
        if (count > len - from) count = len - from;
        char *r = xstrdup(s + from); r[count] = 0;
        push_string(r); free(r);
        break;
    }
    case B_TRANSLIT: {
        /* expand a-z ranges in both sets */
        Text set[2] = {{0}, {0}};
        for (int k = 0; k < 2; k++) {
            const unsigned char *p = (const unsigned char *)ARG(2 + k);
            putch(&set[k], 0); set[k].n = 0; set[k].s[0] = 0;
            for (; *p; p++) {
                if (p[1] == '-' && p[2]) {
                    int a = *p, b = p[2], step = a <= b ? 1 : -1;
                    for (int c = a;; c += step) { putch(&set[k], c); if (c == b) break; }
                    p += 2;
                } else putch(&set[k], *p);
            }
        }
        Text r = {0}; putch(&r, 0); r.n = 0; r.s[0] = 0;
        for (const char *p = ARG(1); *p; p++) {
            const char *f = strchr(set[0].s, *p);
            if (!f) putch(&r, *p);
            else if ((size_t)(f - set[0].s) < set[1].n) putch(&r, set[1].s[f - set[0].s]);
        }
        push_string(r.s); free(r.s); free(set[0].s); free(set[1].s);
        break;
    }
    case B_INCLUDE: case B_SINCLUDE: {
        FILE *f = fopen(ARG(1), "r");
        if (!f) { if (fn == B_INCLUDE) { warn(ARG(1)); status_code = 1; } break; }
        Text t = {0}; putch(&t, 0); t.n = 0; t.s[0] = 0;
        int c; while ((c = getc(f)) != EOF) putch(&t, c);
        fclose(f);
        push_string(t.s); free(t.s);
        break;
    }
    case B_DIVERT: divnum = argc > 1 ? atoi(argv[1]) : 0; break;
    case B_UNDIVERT:
        if (argc == 1) for (int i = 1; i < 10; i++) undivert(i);
        else for (int i = 1; i < argc; i++) undivert(atoi(argv[i]));
        break;
    case B_DIVNUM: number_out(divnum); break;
    case B_DNL: { int c; while ((c = get()) != EOF && c != '\n') {} break; }
    case B_SYSCMD: {
        fflush(stdout);
        int st = system(ARG(1));
        sysval = WIFEXITED(st) ? WEXITSTATUS(st) : WTERMSIG(st) << 8;
        break;
    }
    case B_SYSVAL: number_out(sysval); break;
    case B_MKSTEMP: {
        char *t = xstrdup(ARG(1));
        int fd = mkstemp(t);
        if (fd < 0) { warn(t); status_code = 1; } else { close(fd); quoted_push(t); }
        free(t);
        break;
    }
    case B_M4EXIT: {
        int code = argc > 1 ? atoi(argv[1]) : 0;
        fflush(stdout);
        exit(code ? code : status_code);
    }
    case B_M4WRAP: if (nwraps < 64) wraps[nwraps++] = xstrdup(ARG(1)); break;
    case B_ERRPRINT: for (int i = 1; i < argc; i++) fprintf(stderr, "%s%s", i > 1 ? " " : "", argv[i]); break;
    case B_DUMPDEF:
        for (int i = argc > 1 ? 1 : 0; i < (argc > 1 ? argc : NHASH); i++)
            for (Sym *s = argc > 1 ? symbol(argv[i], 0) : table[i]; s; s = argc > 1 ? NULL : s->next)
                if (s->def) fprintf(stderr, s->def->fn >= 0 ? "%s:\t<%s>\n" : "%s:\t%s\n", s->name, s->def->fn >= 0 ? names[s->def->fn] : s->def->text);
        break;
    case B_TRACEON: case B_TRACEOFF:
        for (int i = argc > 1 ? 1 : 0; i < (argc > 1 ? argc : NHASH); i++)
            for (Sym *s = argc > 1 ? symbol(argv[i], 0) : table[i]; s; s = argc > 1 ? NULL : s->next)
                if (s->def) s->def->traced = fn == B_TRACEON;
        break;
    }
}

/* ---- the scanner ---- */
static void expand_text(const char *text, int argc, char **argv) {
    Text r = {0}; putch(&r, 0); r.n = 0; r.s[0] = 0;
    for (const char *p = text; *p; p++) {
        if (*p != '$' || !p[1]) { putch(&r, *p); continue; }
        char c = p[1];
        if (isdigit((unsigned char)c)) { int k = c - '0'; if (k < argc) puts_(&r, argv[k]); p++; }
        else if (c == '#') { char b[16]; snprintf(b, sizeof b, "%d", argc - 1); puts_(&r, b); p++; }
        else if (c == '*' || c == '@') {
            for (int i = 1; i < argc; i++) {
                if (i > 1) putch(&r, ',');
                if (c == '@') puts_(&r, lquote);
                puts_(&r, argv[i]);
                if (c == '@') puts_(&r, rquote);
            }
            p++;
        } else putch(&r, '$');
    }
    push_string(r.s);
    free(r.s);
}
typedef struct { char **v; int n, cap; } Args;
static void scan_one(int c);
/* gather the arguments after "name(" */
static void arguments(Args *a) {
    Text *outer = collect;
    for (;;) {
        Text t = {0}; putch(&t, 0); t.n = 0; t.s[0] = 0;
        collect = &t;
        int c;
        do c = get(); while (isspace(c));          /* leading unquoted blanks are skipped */
        int level = 0;
        for (;; c = get()) {
            if (c == EOF) die(1, "end of file in argument list");
            if (!level && (c == ',' || c == ')')) break;
            if (c == '(') level++, emit(c);
            else if (c == ')') level--, emit(c);
            else scan_one(c);
            collect = &t;
        }
        if (a->n == a->cap) a->v = xrealloc(a->v, (size_t)(a->cap = a->cap * 2 + 8) * sizeof *a->v);
        a->v[a->n++] = t.s;
        if (c == ')') break;
    }
    collect = outer;
}
static void invoke(Sym *s) {
    Def *d = s->def;
    int fn = d->fn, traced = d->traced;
    char *text = xstrdup(d->text);
    Args a = {0};
    a.v = xrealloc(NULL, (size_t)(a.cap = 8) * sizeof *a.v);
    a.v[a.n++] = xstrdup(s->name);
    int c = get();
    if (c == '(') arguments(&a);
    else unget(c);
    if (traced) fprintf(stderr, "m4trace: -1- %s\n", s->name);
    if (fn >= 0) builtin(fn, a.n, a.v);
    else expand_text(text, a.n, a.v);
    for (int i = 0; i < a.n; i++) free(a.v[i]);
    free(a.v); free(text);
}
/* process the input item beginning with c */
static void scan_one(int c) {
    if (c == '\001' && collect) {                /* builtin token from defn */
        putch(collect, c);
        while (isdigit(c = get())) putch(collect, c);
        unget(c);
    } else if (match(c, lquote)) {
        int level = 1;
        while (level) {
            c = get();
            if (c == EOF) die(1, "end of file in quoted string");
            if (match(c, rquote)) { if (--level) emits(rquote); }
            else if (match(c, lquote)) { level++; emits(lquote); }
            else emit(c);
        }
    } else if (*bcomment && match(c, bcomment)) {
        emits(bcomment);
        while ((c = get()) != EOF) {
            if (match(c, ecomment)) { emits(ecomment); break; }
            emit(c);
        }
    } else if (isalpha(c) || c == '_') {
        Text t = {0};
        do putch(&t, c); while (isalnum(c = get()) || c == '_');
        unget(c);
        Sym *s = symbol(t.s, 0);
        if (s && s->def) invoke(s);
        else emits(t.s);
        free(t.s);
    } else emit(c);
}

int main(int argc, char **argv) {
    prog = "m4";
    for (int i = 0; i <= B_TRACEOFF; i++) define(names[i], "", i, 0);
    define("unix", "", -1, 0);
    int i = 1;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (!strcmp(argv[i], "-s")) continue;          /* sync lines are not produced */
        if (argv[i][1] == 'D' || argv[i][1] == 'U') {
            const char *arg = argv[i][2] ? argv[i] + 2 : i + 1 < argc ? argv[++i] : NULL;
            if (!arg) die(1, "missing macro name");
            char *name = xstrdup(arg), *eq = strchr(name, '=');
            if (argv[i][1] == 'U' && argv[i][2]) undefine(name, 1);
            else { if (eq) *eq = 0; define(name, eq ? eq + 1 : "", -1, 0); }
            free(name);
        } else die(1, "usage: m4 [-s] [-D name[=val]]... [-U name]... file...");
    }
    static char *dash[] = {"-"};
    filenames = i < argc ? argv + i : dash;
    nfiles = i < argc ? argc - i : 1;
    int c;
    for (;;) {
        while ((c = get()) != EOF) scan_one(c);
        if (!nwraps) break;
        char *w = wraps[0];
        memmove(wraps, wraps + 1, (size_t)--nwraps * sizeof *wraps);
        push_string(w);
        free(w);
    }
    flush_all();
    return fflush(stdout) ? 1 : status_code;
}
