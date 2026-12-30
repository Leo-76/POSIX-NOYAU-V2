#include "common.h"
typedef struct Addr { int type; long line; regex_t *re; } Addr;    /* 0 none, 1 line, 2 $, 3 regex */
typedef struct Cmd {
    Addr a, b; int neg, active; char op;
    char *text, *label; regex_t *re; char *repl; long nth; int global, print; FILE *wfile; int target, end;
} Cmd;
static Cmd *cmds; static int ncmds;
static const char *src; static regex_t *lastre;
static int quiet, extended;

static void fail(const char *m) { die(1, "%s", m); }
static void blanks(void) { while (*src == ' ' || *src == '\t') src++; }
static regex_t *compile(char *pattern, int nosub) {
    (void)nosub;
    if (!*pattern) return NULL;                 /* empty: reuse the last one at run time */
    regex_t *r = xrealloc(NULL, sizeof *r);
    if (regcomp(r, pattern, extended ? REG_EXTENDED : 0)) die(1, "bad regular expression: %s", pattern);
    return r;
}
/* read up to an unescaped delimiter; \delim becomes delim, \n becomes newline */
static char *delimited(char d, int regex) {
    size_t n = 0, cap = 64; char *o = xrealloc(NULL, cap);
    int inset = 0;
    for (;; src++) {
        if (n + 3 >= cap) o = xrealloc(o, cap *= 2);
        if (!*src || *src == '\n') fail("unterminated pattern");
        if (*src == d && !inset) { src++; break; }
        if (*src == '\\' && src[1]) {
            src++;
            if (*src == 'n' && regex) o[n++] = '\n';
            else if (*src == d) o[n++] = d;
            else { o[n++] = '\\'; o[n++] = *src; }
            continue;
        }
        if (regex && *src == '[' && !inset) {
            inset = 1; o[n++] = '[';
            if (src[1] == '^') o[n++] = *++src;
            if (src[1] == ']') o[n++] = *++src;
            continue;
        }
        if (inset && *src == '[' && (src[1] == ':' || src[1] == '.' || src[1] == '=')) {
            char t = src[1];
            o[n++] = *src++; o[n++] = *src++;
            while (*src && !(*src == t && src[1] == ']')) { if (n + 3 >= cap) o = xrealloc(o, cap *= 2); o[n++] = *src++; }
            if (!*src) fail("unterminated bracket");
            o[n++] = *src++; o[n++] = *src;
            continue;
        }
        if (inset && *src == ']') inset = 0;
        o[n++] = *src;
    }
    o[n] = 0;
    return o;
}
static Addr address(void) {
    Addr a = {0};
    if (isdigit((unsigned char)*src)) a.type = 1, a.line = strtol(src, (char **)&src, 10);
    else if (*src == '$') a.type = 2, src++;
    else if (*src == '/' || (*src == '\\' && src[1])) {
        if (*src == '\\') src++;
        char d = *src++;
        a.type = 3; a.re = compile(delimited(d, 1), 1);
    }
    return a;
}
static char *rest(void) {                       /* file name or label up to the newline */
    blanks();
    size_t n = strcspn(src, "\n");
    char *s = xrealloc(NULL, n + 1); memcpy(s, src, n); s[n] = 0; src += n;
    return s;
}
static char *label(void) {                     /* ';' also ends a label, as is customary */
    blanks();
    size_t n = strcspn(src, "; \t\n}");
    char *s = xrealloc(NULL, n + 1); memcpy(s, src, n); s[n] = 0; src += n;
    return s;
}
static char *textarg(void) {                    /* a, i, c */
    blanks();
    if (*src == '\\' && src[1] == '\n') src += 2;
    else if (*src == '\\') src++;
    size_t n = 0, cap = 64; char *o = xrealloc(NULL, cap);
    for (; *src && *src != '\n'; src++) {
        if (n + 2 >= cap) o = xrealloc(o, cap *= 2);
        if (*src == '\\' && src[1]) src++;
        o[n++] = *src;
    }
    o[n] = 0;
    return o;
}
static void parse(void) {
    int open[64], depth = 0;
    for (;;) {
        while (*src == ' ' || *src == '\t' || *src == '\n' || *src == ';') src++;
        if (!*src) break;
        if (*src == '#') { if (src[1] == 'n' && (src[2] == '\n' || !src[2]) && !ncmds) quiet = 1; src += strcspn(src, "\n"); continue; }
        Cmd c = {0};
        c.a = address();
        if (c.a.type && *src == ',') { src++; blanks(); c.b = address(); if (!c.b.type) fail("missing address"); }
        blanks();
        while (*src == '!') { c.neg = 1; src++; blanks(); }
        c.op = *src++;
        cmds = xrealloc(cmds, (size_t)(ncmds + 1) * sizeof *cmds);
        switch (c.op) {
        case '{': if (depth == 64) fail("too many {"); open[depth++] = ncmds; break;
        case '}': if (!depth) fail("unexpected }"); cmds[open[--depth]].end = ncmds; break;
        case 'a': case 'i': case 'c': c.text = textarg(); break;
        case 'b': case 't': case ':': c.label = label(); break;
        case 'r': c.text = rest(); break;
        case 'w': c.wfile = fopen(rest(), "w"); if (!c.wfile) fail("cannot open write file"); break;
        case 's': {
            char d = *src++;
            if (!d || d == '\n' || d == '\\') fail("bad delimiter");
            c.re = compile(delimited(d, 1), 0);
            c.repl = delimited(d, 0);
            c.nth = 1;
            for (;; src++) {
                if (*src == 'g') c.global = 1;
                else if (*src == 'p') c.print = 1;
                else if (isdigit((unsigned char)*src)) { c.nth = strtol(src, (char **)&src, 10); src--; }
                else if (*src == 'w') { src++; c.wfile = fopen(rest(), "w"); if (!c.wfile) fail("cannot open write file"); break; }
                else break;
            }
            break;
        }
        case 'y': {
            char d = *src++;
            char *f = delimited(d, 1), *t = delimited(d, 1);
            unsigned char *map = xrealloc(NULL, 256);
            for (int i = 0; i < 256; i++) map[i] = (unsigned char)i;
            char *p = f, *q = t;
            while (*p && *q) {
                unsigned char x = (unsigned char)*p++, y = (unsigned char)*q++;
                if (x == '\\' && *p) x = *p == 'n' ? '\n' : (unsigned char)*p, p++;
                if (y == '\\' && *q) y = *q == 'n' ? '\n' : (unsigned char)*q, q++;
                map[x] = y;
            }
            if (*p || *q) fail("y strings differ in length");
            c.text = (char *)map;
            break;
        }
        case 'd': case 'D': case 'g': case 'G': case 'h': case 'H': case 'l': case 'n': case 'N': case 'p': case 'P': case 'q': case 'x': case '=': break;
        default: die(1, "unknown command: %c", c.op);
        }
        cmds[ncmds++] = c;
        if (c.op != '{') { blanks(); if (*src && !strchr(";\n}#", *src)) fail("extra characters after command"); }
    }
    if (depth) fail("missing }");
    for (int i = 0; i < ncmds; i++) if (cmds[i].op == 'b' || cmds[i].op == 't') {
        cmds[i].target = ncmds;
        if (*cmds[i].label) {
            int j = 0;
            while (j < ncmds && !(cmds[j].op == ':' && !strcmp(cmds[j].label, cmds[i].label))) j++;
            if (j == ncmds) die(1, "undefined label: %s", cmds[i].label);
            cmds[i].target = j;
        }
    }
}
typedef struct { char *s; size_t n, cap; } Buf;
static void put(Buf *b, const char *s, size_t n) {
    if (b->n + n + 1 > b->cap) b->s = xrealloc(b->s, b->cap = (b->n + n + 1) * 2);
    memcpy(b->s + b->n, s, n); b->n += n; b->s[b->n] = 0;
}
static void set(Buf *b, const char *s) { b->n = 0; put(b, s, strlen(s)); }

static char **files; static int nfiles, fileno_; static FILE *cur; static long lineno;
static int peeked = -2;
static FILE *nextfile(void) {
    while (fileno_ < nfiles) { FILE *f = input(files[fileno_++]); if (f) return f; }
    return NULL;
}
static int more(void) {
    for (;;) {
        if (!cur) return 0;
        if (peeked == -2) peeked = getc(cur);
        if (peeked != EOF) return 1;
        release(cur); cur = nextfile(); peeked = -2;
    }
}
static int readline(Buf *b) {
    if (!more()) return 0;
    int c = peeked; peeked = -2;
    b->n = 0; put(b, "", 0);
    for (; c != EOF && c != '\n'; c = getc(cur)) { char x = (char)c; put(b, &x, 1); }
    lineno++;
    return 1;
}
static regex_t *use(regex_t *r) { if (r) return lastre = r; if (!lastre) fail("no previous regular expression"); return lastre; }
static int matches(const Addr *a, const Buf *pat) {
    if (a->type == 1) return lineno == a->line;
    if (a->type == 2) return !more();
    return !regexec(use(a->re), pat->s, 0, NULL, 0);
}
static int selected(Cmd *c, const Buf *pat, int *last) {
    int r;
    *last = 1;
    if (!c->a.type) r = 1;
    else if (!c->b.type) r = matches(&c->a, pat);
    else if (c->active) {
        r = 1;
        if (c->b.type == 1 ? lineno >= c->b.line : matches(&c->b, pat)) c->active = 0; else *last = 0;
    } else if (matches(&c->a, pat)) {
        r = 1;
        if (!(c->b.type == 1 && c->b.line <= lineno)) c->active = 1, *last = 0;
    } else r = 0;
    return c->neg ? !r : r;
}
static int substitute(Cmd *c, Buf *pat) {
    regex_t *re = use(c->re);
    Buf out = {0};
    put(&out, "", 0);
    size_t at = 0; long count = 0; int done = 0;
    size_t prevend = (size_t)-1;
    regmatch_t m[10];
    while (at <= pat->n && !regexec(re, pat->s + at, 10, m, at ? REG_NOTBOL : 0)) {
        size_t so = at + (size_t)m[0].rm_so, eo = at + (size_t)m[0].rm_eo;
        put(&out, pat->s + at, so - at);
        int empty = so == eo;
        if (!(empty && so == prevend)) count++;
        if (!(empty && so == prevend) && (count == c->nth || (c->global && count > c->nth))) {
            for (const char *r = c->repl; *r; r++) {
                int g = -1;
                if (*r == '&') g = 0;
                else if (*r == '\\' && r[1]) { r++; if (isdigit((unsigned char)*r)) g = *r - '0'; else { put(&out, r, 1); continue; } }
                if (g < 0) put(&out, r, 1);
                else if (m[g].rm_so >= 0) put(&out, pat->s + at + m[g].rm_so, (size_t)(m[g].rm_eo - m[g].rm_so));
            }
            done = 1;
        } else put(&out, pat->s + so, eo - so);
        prevend = eo;
        at = eo;
        if (done && !c->global) break;
        if (empty) { if (at < pat->n) put(&out, pat->s + at, 1); at++; }
    }
    if (at < pat->n) put(&out, pat->s + at, pat->n - at);
    if (done) { free(pat->s); *pat = out; } else free(out.s);
    return done;
}
static void visible(const char *s, size_t n) {
    int col = 0;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        char t[5];
        static const char from[] = "\\\a\b\f\n\r\t\v", to[] = "\\abfnrtv";
        const char *q = c ? strchr(from, c) : NULL;
        if (q) snprintf(t, sizeof t, "\\%c", to[q - from]);
        else if (c < 32 || c > 126) snprintf(t, sizeof t, "\\%03o", c);
        else t[0] = (char)c, t[1] = 0;
        int w = (int)strlen(t);
        if (col + w > 69) { puts("\\"); col = 0; }
        fputs(t, stdout); col += w;
    }
    puts("$");
}
int main(int argc, char **argv) {
    prog = "sed";
    Buf script = {0};
    int c, given = 0;
    while ((c = getopt(argc, argv, "nEre:f:")) != -1) {
        if (c == 'n') quiet = 1;
        else if (c == 'E' || c == 'r') extended = 1;
        else if (c == 'e') { put(&script, optarg, strlen(optarg)); put(&script, "\n", 1); given = 1; }
        else if (c == 'f') {
            FILE *f = fopen(optarg, "r"); if (!f) die(1, "%s: %s", optarg, strerror(errno));
            int ch; while ((ch = getc(f)) != EOF) { char x = (char)ch; put(&script, &x, 1); }
            put(&script, "\n", 1); fclose(f); given = 1;
        } else return 1;
    }
    NEXT(argv, argc);
    if (!given) { if (!argc) die(1, "missing script"); put(&script, argv[0], strlen(argv[0])); argv++, argc--; }
    put(&script, "", 0);
    src = script.s;
    parse();
    static char *std[] = {"-"};
    files = argc ? argv : std; nfiles = argc ? argc : 1;
    cur = nextfile();
    Buf pat = {0}, hold = {0}, app = {0};
    put(&hold, "", 0); put(&app, "", 0);
    int restart = 0, quit = 0;
    while (!quit && (restart || readline(&pat))) {
        restart = 0;
        int replaced = 0, deleted = 0;
        for (int i = 0; i < ncmds && !deleted && !quit; i++) {
            Cmd *k = &cmds[i];
            if (k->op == '}' || k->op == ':') continue;
            int last;
            if (!selected(k, &pat, &last)) { if (k->op == '{') i = k->end; continue; }
            switch (k->op) {
            case '{': break;
            case 'a': put(&app, k->text, strlen(k->text)); put(&app, "\n", 1); break;
            case 'r': {
                FILE *f = fopen(k->text, "r");
                if (f) { int ch; while ((ch = getc(f)) != EOF) { char x = (char)ch; put(&app, &x, 1); } fclose(f); }
                break;
            }
            case 'i': puts(k->text); break;
            case 'c': if (!k->a.type || !k->b.type || k->neg || last) puts(k->text); deleted = 1; break;
            case 'd': deleted = 1; break;
            case 'D': {
                char *nl = strchr(pat.s, '\n');
                deleted = 1;
                if (nl) { size_t drop = (size_t)(nl - pat.s) + 1; memmove(pat.s, pat.s + drop, pat.n - drop + 1); pat.n -= drop; restart = 1; }
                break;
            }
            case 'g': set(&pat, hold.s); break;
            case 'G': put(&pat, "\n", 1); put(&pat, hold.s, hold.n); break;
            case 'h': set(&hold, pat.s); break;
            case 'H': put(&hold, "\n", 1); put(&hold, pat.s, pat.n); break;
            case 'x': { Buf t = pat; pat = hold; hold = t; break; }
            case 'l': visible(pat.s, pat.n); break;
            case 'n':
                if (!more()) { quit = 1; break; }
                if (!quiet) puts(pat.s);
                fputs(app.s, stdout); app.n = 0; app.s[0] = 0;
                readline(&pat); replaced = 0;
                break;
            case 'N':
                if (!more()) { quit = 1; break; }       /* at end of input the pattern space is printed */
                { Buf t = {0}; readline(&t); put(&pat, "\n", 1); put(&pat, t.s, t.n); free(t.s); }
                break;
            case 'p': puts(pat.s); break;
            case 'P': printf("%.*s\n", (int)strcspn(pat.s, "\n"), pat.s); break;
            case 'q': quit = 1; break;
            case '=': printf("%ld\n", lineno); break;
            case 's':
                if (substitute(k, &pat)) {
                    replaced = 1;
                    if (k->print) puts(pat.s);
                    if (k->wfile) fprintf(k->wfile, "%s\n", pat.s);
                }
                break;
            case 'y': for (size_t j = 0; j < pat.n; j++) pat.s[j] = (char)((unsigned char *)k->text)[(unsigned char)pat.s[j]]; break;
            case 'w': fprintf(k->wfile, "%s\n", pat.s); break;
            case 'b': i = k->target - 1; break;
            case 't': if (replaced) { replaced = 0; i = k->target - 1; } break;
            }
        }
        if (!deleted && !quiet) puts(pat.s);
        fputs(app.s, stdout); app.n = 0; app.s[0] = 0;
    }
    for (int i = 0; i < ncmds; i++) if (cmds[i].wfile && fclose(cmds[i].wfile)) warn("write");
    return finish();
}
