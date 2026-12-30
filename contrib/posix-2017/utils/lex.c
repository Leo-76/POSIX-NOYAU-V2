/* lex: scanner generator. Regular expressions -> NFA -> DFA tables.
 * Variable-length trailing context (both sides of '/' of unknown length) is rejected. */
#include "common.h"
#include <wctype.h>
enum { MAXNFA = 20000, MAXDFA = 8000, MAXRULES = 1000, MAXCOND = 64 };
typedef unsigned char CSet[32];
typedef struct { int kind, out, out2; CSet set; } Nfa;          /* kind: 0 epsilon, 1 set, 2 accept */
static Nfa nfa[MAXNFA]; static int nnfa;
typedef struct { int start, end, len; } Frag;                    /* len: fixed length or -1 */
typedef struct { char *action; int line, bol, trail_head, trail_tail, nfa; unsigned long long conds; int explicit_cond; } Rule;
static Rule rules[MAXRULES]; static int nrules;
static struct { char *name, *value; } defs[500]; static int ndefs;
static char *conds[MAXCOND] = {"INITIAL"}; static int exclusive[MAXCOND], nconds = 1;
static const char *file = "lex.yy.c"; static int line;
static int array_text;
static void fail(const char *m) { die(1, "line %d: %s", line, m); }

static void set_bit(CSet s, int c) { s[c >> 3] |= (unsigned char)(1 << (c & 7)); }
static int has_bit(const CSet s, int c) { return s[c >> 3] >> (c & 7) & 1; }
static int node(int kind) { if (nnfa == MAXNFA) fail("expressions too large"); nfa[nnfa] = (Nfa){kind, -1, -1, {0}}; return nnfa++; }
static Frag empty(void) { int s = node(0); return (Frag){s, s, 0}; }
static Frag single(const CSet set) { int a = node(1), b = node(0); memcpy(nfa[a].set, set, sizeof(CSet)); nfa[a].out = b; return (Frag){a, b, 1}; }
static Frag literal(int c) { CSet s = {0}; set_bit(s, c); return single(s); }
static Frag cat(Frag a, Frag b) { nfa[a.end].out = b.start; return (Frag){a.start, b.end, a.len < 0 || b.len < 0 ? -1 : a.len + b.len}; }
static Frag alt(Frag a, Frag b) {
    int s = node(0), e = node(0);
    nfa[s].out = a.start; nfa[s].out2 = b.start; nfa[a.end].out = e; nfa[b.end].out = e;
    return (Frag){s, e, a.len == b.len ? a.len : -1};
}
static Frag repeat(Frag a, int optional, int loop) {
    int s = node(0), e = node(0);
    nfa[s].out = a.start; if (optional) nfa[s].out2 = e;
    nfa[a.end].out = e; if (loop) nfa[a.end].out2 = a.start;
    return (Frag){s, e, -1};
}
static int escape(const char **p) {
    int c = (unsigned char)*(*p)++;
    if (c != '\\' || !**p) return c;
    c = (unsigned char)*(*p)++;
    if (c >= '0' && c <= '7') { int v = c - '0'; for (int i = 0; i < 2 && **p >= '0' && **p <= '7'; i++) v = v * 8 + *(*p)++ - '0'; return v & 255; }
    if (c == 'x' && isxdigit((unsigned char)**p)) { int v = 0; while (isxdigit((unsigned char)**p)) { int d = *(*p)++; v = v * 16 + (isdigit(d) ? d - '0' : (d | 32) - 'a' + 10); } return v & 255; }
    const char *f = strchr("ntrfvab", c);
    return f && c ? (unsigned char)"\n\t\r\f\v\a\b"[f - "ntrfvab"] : c;
}
static Frag expr(const char **p);
static Frag atom(const char **p) {
    char c = **p;
    if (c == '(') { (*p)++; Frag f = expr(p); if (**p != ')') fail("missing )"); (*p)++; return f; }
    if (c == '"') {
        (*p)++;
        Frag f = empty();
        while (**p && **p != '"') f = cat(f, literal(escape(p)));
        if (**p != '"') fail("missing \"");
        (*p)++;
        return f;
    }
    if (c == '.') { (*p)++; CSet s; memset(s, 0xff, sizeof s); s['\n' >> 3] &= (unsigned char)~(1 << ('\n' & 7)); return single(s); }
    if (c == '[') {
        (*p)++;
        CSet s = {0}; int neg = 0, first = 1;
        if (**p == '^') neg = 1, (*p)++;
        while (**p && (first || **p != ']')) {
            first = 0;
            if (**p == '[' && (*p)[1] == ':') {
                const char *e = strstr(*p + 2, ":]");
                if (!e) fail("bad character class");
                char name[16]; snprintf(name, sizeof name, "%.*s", (int)(e - *p - 2), *p + 2);
                wctype_t t = wctype(name);
                if (!t) fail("unknown character class");
                for (int k = 0; k < 128; k++) if (iswctype((wint_t)k, t)) set_bit(s, k);
                *p = e + 2;
                continue;
            }
            int a = escape(p), b = a;
            if (**p == '-' && (*p)[1] && (*p)[1] != ']') { (*p)++; b = escape(p); }
            for (int k = a; k <= b; k++) set_bit(s, k);
        }
        if (**p != ']') fail("missing ]");
        (*p)++;
        if (neg) for (int i = 0; i < 32; i++) s[i] = (unsigned char)~s[i];
        return single(s);
    }
    if (c == '{' && (isalpha((unsigned char)(*p)[1]) || (*p)[1] == '_')) {
        const char *e = strchr(*p, '}');
        if (!e) fail("missing }");
        for (int i = 0; i < ndefs; i++)
            if (strlen(defs[i].name) == (size_t)(e - *p - 1) && !strncmp(defs[i].name, *p + 1, (size_t)(e - *p - 1))) {
                const char *q = defs[i].value;
                static int depth;
                if (++depth > 40) fail("recursive definition");
                Frag f = expr(&q);
                depth--;
                if (*q) fail("bad definition");
                *p = e + 1;
                return f;
            }
        fail("undefined name");
    }
    if (strchr("*+?|)", c)) fail("misplaced operator");
    return literal(escape(p));
}
static int ends(const char *p) { return !*p || *p == ' ' || *p == '\t' || *p == '|' || *p == ')' || *p == '/' || (*p == '$' && (!p[1] || p[1] == ' ' || p[1] == '\t')); }
static Frag piece(const char **p) {
    const char *begin = *p;
    Frag f = atom(p);
    for (;;) {
        if (**p == '*') (*p)++, f = repeat(f, 1, 1);
        else if (**p == '+') (*p)++, f = repeat(f, 0, 1);
        else if (**p == '?') (*p)++, f = repeat(f, 1, 0);
        else if (**p == '{' && isdigit((unsigned char)(*p)[1])) {
            const char *brace = *p;
            char *e;
            long lo = strtol(*p + 1, &e, 10), hi = lo;
            if (*e == ',') { e++; hi = isdigit((unsigned char)*e) ? strtol(e, &e, 10) : -1; }
            if (*e != '}' || lo > 255 || hi > 255 || (hi >= 0 && hi < lo)) fail("bad repetition");
            /* expand by parsing the repeated part again */
            char *sub = strndup(begin, (size_t)(brace - begin));
            Frag r = empty();
            long total = hi < 0 ? lo + 1 : hi;
            for (long i = 0; i < total; i++) {
                const char *q = sub;
                Frag g = piece(&q);
                if (hi < 0 && i == lo) g = repeat(g, 1, 1); else if (i >= lo) { g = repeat(g, 1, 0); }
                r = cat(r, g);
            }
            free(sub);
            f = r; *p = e + 1;
        } else return f;
    }
}
static Frag sequence(const char **p) {
    Frag f = piece(p);
    while (!ends(*p)) f = cat(f, piece(p));
    return f;
}
static Frag expr(const char **p) {
    Frag f = sequence(p);
    while (**p == '|') { (*p)++; f = alt(f, sequence(p)); }
    return f;
}

static char **lines; static int nlines;
/* collect an action starting at text, spanning lines while braces are open */
static char *action(const char *p, int *i) {
    char *b = NULL; size_t n = 0; FILE *f = open_memstream(&b, &n);
    int depth = 0, comment = 0;
    for (;;) {
        char quote = 0;
        for (; *p; p++) {
            putc(*p, f);
            if (comment) { if (*p == '*' && p[1] == '/') putc(*++p, f), comment = 0; continue; }
            if (quote) { if (*p == '\\' && p[1]) putc(*++p, f); else if (*p == quote) quote = 0; continue; }
            if (*p == '"' || *p == '\'') quote = *p;
            else if (*p == '/' && p[1] == '*') putc(*++p, f), comment = 1;
            else if (*p == '/' && p[1] == '/') { fputs(p + 1, f); break; }
            else if (*p == '{') depth++; else if (*p == '}') depth--;
        }
        if (depth <= 0 && !comment) break;
        if (*i + 1 >= nlines) fail("unterminated action");
        putc('\n', f);
        p = lines[++*i];
    }
    fclose(f);
    return b;
}
static int find_cond(const char *s, size_t n) {
    for (int i = 0; i < nconds; i++) if (strlen(conds[i]) == n && !strncmp(conds[i], s, n)) return i;
    fail("unknown start condition");
    return 0;
}

/* ---- DFA ---- */
static unsigned char mark[MAXNFA];
static void close_over(int s, int *list, int *n) {
    if (s < 0 || mark[s]) return;
    mark[s] = 1; list[(*n)++] = s;
    if (nfa[s].kind == 0) { close_over(nfa[s].out, list, n); close_over(nfa[s].out2, list, n); }
}
static int int_cmp(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
typedef struct { int *set, n; short *next; } Dfa;
static Dfa dfa[MAXDFA]; static int ndfa;
static int intern(int *list, int n) {
    qsort(list, (size_t)n, sizeof *list, int_cmp);
    for (int i = 0; i < ndfa; i++) if (dfa[i].n == n && !memcmp(dfa[i].set, list, (size_t)n * sizeof *list)) return i;
    if (ndfa == MAXDFA) fail("too many states");
    dfa[ndfa].set = xrealloc(NULL, (size_t)n * sizeof(int) + 1);
    memcpy(dfa[ndfa].set, list, (size_t)n * sizeof(int));
    dfa[ndfa].n = n;
    dfa[ndfa].next = xrealloc(NULL, 256 * sizeof(short));
    return ndfa++;
}

static const char *runtime =
"#define ECHO ((void)fwrite(yytext, 1, (size_t)yyleng, yyout))\n"
"#define BEGIN yystart = 1 + 2 *\n"
"#define YY_START ((yystart - 1) / 2)\n"
"#define REJECT goto yyreject\n"
"static int yystart = 1, yymore_len, yymore_flag, yybol = 1;\n"
"static unsigned char *yybuf; static size_t yyhead, yytail, yycap;\n"
"static void yyreserve(size_t front) {\n"
"    if (yytail + 1 < yycap && yyhead >= front) return;\n"
"    size_t n = yytail - yyhead, cap = (n + front) * 2 + 1024;\n"
"    unsigned char *b = malloc(cap);\n    if (!b) { fputs(\"lex: out of memory\\n\", stderr); exit(2); }\n"
"    if (n) memcpy(b + front + 16, yybuf + yyhead, n);\n"
"    free(yybuf); yybuf = b; yycap = cap; yyhead = front + 16; yytail = yyhead + n;\n}\n"
"/* make the character at offset i from the head available; 0 at end of input */\n"
"static int yyfill(size_t i) {\n"
"    while (yyhead + i >= yytail) {\n        int c = getc(yyin);\n        if (c == EOF) return 0;\n        yyreserve(0);\n        yybuf[yytail++] = (unsigned char)c;\n    }\n    return 1;\n}\n"
"static int input(void) {\n    if (!yyfill(0)) { if (yywrap()) return 0; return input(); }\n    int c = yybuf[yyhead++];\n    yybol = c == '\\n';\n    return c;\n}\n"
"static void unput(int c) {\n    if (!yyhead) yyreserve(64);\n    yybuf[--yyhead] = (unsigned char)c;\n}\n"
"#define yymore() (yymore_flag = 1)\n"
"#define yyless(n) do { int yyk = (n); while (yyleng > yyk) unput((unsigned char)yytext[--yyleng]); yytext[yyleng] = 0; } while (0)\n";

static void print_string_table(FILE *out, const char *name, const int *v, int n) {
    fprintf(out, "static const short %s[] = {", name);
    for (int i = 0; i < n; i++) fprintf(out, "%s%d,", i % 16 ? " " : "\n    ", v[i]);
    fputs("\n};\n", out);
}

int main(int argc, char **argv) {
    prog = "lex";
    int c, to_stdout = 0, stats = 0;
    while ((c = getopt(argc, argv, "tnv")) != -1) { if (c == 't') to_stdout = 1; else if (c == 'v') stats = 1; else if (c == 'n') stats = 0; else return 1; }
    size_t cap = 0;
    for (int a = optind; a < argc || a == optind; a++) {
        FILE *f = a < argc ? input(argv[a]) : stdin;
        if (!f) return 1;
        char *s = NULL; ssize_t n;
        while ((n = getline(&s, &cap, f)) >= 0) {
            if (n && s[n - 1] == '\n') s[n - 1] = 0;
            lines = xrealloc(lines, (size_t)(nlines + 1) * sizeof *lines);
            lines[nlines++] = xstrdup(s);
        }
        free(s); cap = 0;
    }
    FILE *out = to_stdout ? stdout : fopen(file, "w");
    if (!out) die(1, "cannot create %s", file);
    char *top = NULL, *local = NULL, *tail = NULL; size_t topn = 0, localn = 0, tailn = 0;
    FILE *topf = open_memstream(&top, &topn), *localf = open_memstream(&local, &localn), *tailf = open_memstream(&tail, &tailn);
    int i = 0;
    /* definitions section */
    for (; i < nlines; i++) {
        char *s = lines[i];
        line = i + 1;
        if (!strncmp(s, "%%", 2)) break;
        if (!strcmp(s, "%{")) { for (i++; i < nlines && strcmp(lines[i], "%}"); i++) fprintf(topf, "%s\n", lines[i]); continue; }
        if (*s == ' ' || *s == '\t') { fprintf(topf, "%s\n", s); continue; }
        if (!*s) continue;
        if (s[0] == '/' && s[1] == '*') { for (; i < nlines; i++) { fprintf(topf, "%s\n", lines[i]); if (strstr(lines[i], "*/")) break; } continue; }
        if (*s == '%') {
            if (!strcmp(s, "%array")) array_text = 1;
            else if (strchr("sSxX", s[1]) && (!s[2] || isalpha((unsigned char)s[2]) || isspace((unsigned char)s[2]))) {
                int x = s[1] == 'x' || s[1] == 'X';
                char *copy = xstrdup(s);
                strtok(copy, " \t");
                for (char *t; (t = strtok(NULL, " \t,"));) { if (nconds == MAXCOND) fail("too many start conditions"); conds[nconds] = xstrdup(t); exclusive[nconds++] = x; }
            } else if (!strchr("pneakorsx", s[1]) && strcmp(s, "%pointer")) fail("unknown directive");
            continue;
        }
        size_t k = strcspn(s, " \t");
        const char *v = s + k + strspn(s + k, " \t");
        if (!*v || ndefs == 500) fail("bad definition");
        defs[ndefs].name = strndup(s, k);
        size_t vl = strlen(v); while (vl && (v[vl - 1] == ' ' || v[vl - 1] == '\t')) vl--;
        defs[ndefs++].value = strndup(v, vl);
    }
    if (i == nlines) fail("missing %%");
    /* rules section */
    unsigned long long scope = 0; int in_scope = 0;
    for (i++; i < nlines; i++) {
        const char *s = lines[i];
        line = i + 1;
        if (!strncmp(s, "%%", 2)) break;
        if (!strcmp(s, "%{")) { for (i++; i < nlines && strcmp(lines[i], "%}"); i++) fprintf(localf, "%s\n", lines[i]); continue; }
        if (!*s) continue;
        if (*s == ' ' || *s == '\t') {
            const char *q = s + strspn(s, " \t");
            if (in_scope && *q == '}') { in_scope = 0; continue; }
            if (!*q) continue;
            if (!nrules && !in_scope) { fprintf(localf, "%s\n", s); continue; }
            if (!in_scope) continue;
            s = q;
        }
        if (in_scope && *s == '}') { in_scope = 0; continue; }
        if (nrules == MAXRULES) fail("too many rules");
        Rule *r = &rules[nrules];
        const char *p = s;
        if (*p == '<' && strncmp(p, "<<EOF>>", 7)) {
            const char *e = strchr(p, '>');
            if (!e) fail("missing >");
            unsigned long long m = 0;
            for (const char *q = p + 1; q < e;) {
                size_t k = strcspn(q, ",>");
                m |= k == 1 && *q == '*' ? ~0ULL : 1ULL << find_cond(q, k);
                q += k + 1;
            }
            p = e + 1;
            if (*p == '{' && !p[1]) { scope = m; in_scope = 1; continue; }
            r->conds = m; r->explicit_cond = 1;
        } else if (in_scope) r->conds = scope, r->explicit_cond = 1;
        if (*p == '^') r->bol = 1, p++;
        Frag head = expr(&p), whole = head;
        r->trail_head = -1; r->trail_tail = -1;
        Frag trail = {0, 0, 0};
        int has_trail = 0;
        if (*p == '/') { p++; trail = expr(&p); has_trail = 1; }
        else if (*p == '$') { p++; trail = literal('\n'); has_trail = 1; }
        if (has_trail) {
            if (trail.len >= 0) r->trail_tail = trail.len; else if (head.len >= 0) r->trail_head = head.len; else fail("variable-length trailing context is not supported");
            whole = cat(head, trail);
        }
        if (*p && *p != ' ' && *p != '\t') fail("bad expression");
        p += strspn(p, " \t");
        int acc = node(2);
        nfa[acc].out2 = nrules;
        nfa[whole.end].out = acc;
        r->nfa = whole.start;
        r->line = line;
        if (!strcmp(p, "|")) r->action = NULL; else r->action = action(p, &i);
        nrules++;
    }
    for (i++; i < nlines; i++) fprintf(tailf, "%s\n", lines[i]);
    fclose(topf); fclose(localf); fclose(tailf);
    /* one start state per condition, with and without beginning-of-line */
    int *list = xrealloc(NULL, MAXNFA * sizeof *list);
    int starts[MAXCOND * 2];
    for (int k = 0; k < nconds * 2; k++) {
        int cond = k / 2, bol = k & 1, n = 0;
        memset(mark, 0, (size_t)nnfa);
        for (int r = 0; r < nrules; r++) {
            int active = rules[r].explicit_cond ? (rules[r].conds >> cond & 1) : !exclusive[cond];
            if (active && (!rules[r].bol || bol)) close_over(rules[r].nfa, list, &n);
        }
        starts[k] = intern(list, n);
    }
    for (int d = 0; d < ndfa; d++) {
        for (int ch = 0; ch < 256; ch++) {
            int n = 0;
            memset(mark, 0, (size_t)nnfa);
            for (int k = 0; k < dfa[d].n; k++) { const Nfa *s = &nfa[dfa[d].set[k]]; if (s->kind == 1 && has_bit(s->set, ch)) close_over(s->out, list, &n); }
            dfa[d].next[ch] = (short)(n ? intern(list, n) : -1);
        }
    }
    /* equivalence classes of input characters */
    int cls[256], ncls = 0, rep[256];
    for (int ch = 0; ch < 256; ch++) {
        int k = 0;
        for (; k < ncls; k++) { int d = 0; while (d < ndfa && dfa[d].next[ch] == dfa[d].next[rep[k]]) d++; if (d == ndfa) break; }
        if (k == ncls) rep[ncls++] = ch;
        cls[ch] = k;
    }
    fputs("#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n", out);
    fputs("FILE *yyin, *yyout;\nint yyleng;\nint yylex(void);\nint yywrap(void);\n", out);
    fputs(array_text ? "#ifndef YYLMAX\n#define YYLMAX 8192\n#endif\nchar yytext[YYLMAX];\n" : "char *yytext;\nstatic size_t yytext_cap;\n", out);
    for (int k = 1; k < nconds; k++) fprintf(out, "#define %s %d\n", conds[k], k);
    fputs("#define INITIAL 0\n", out);
    fputs(top, out);
    fputs(runtime, out);
    print_string_table(out, "yyclass", cls, 256);
    int *v = xrealloc(NULL, (size_t)(ndfa * ncls + 1) * sizeof *v);
    for (int d = 0; d < ndfa; d++) for (int k = 0; k < ncls; k++) v[d * ncls + k] = dfa[d].next[rep[k]];
    print_string_table(out, "yynext", v, ndfa * ncls);
    fprintf(out, "#define YYNCLASS %d\n", ncls);
    /* accepting rules of each state, in priority order, terminated by -1 */
    int *accidx = xrealloc(NULL, (size_t)ndfa * sizeof *accidx), *acc = NULL, na = 0, acap = 0;
    for (int d = 0; d < ndfa; d++) {
        accidx[d] = na;
        for (int k = 0; k <= dfa[d].n; k++) {
            if (na + 2 > acap) acc = xrealloc(acc, (size_t)(acap = acap * 2 + 256) * sizeof *acc);
            if (k == dfa[d].n) { acc[na++] = -1; break; }
            if (nfa[dfa[d].set[k]].kind == 2) acc[na++] = nfa[dfa[d].set[k]].out2;       /* sets are sorted: rule order */
        }
    }
    print_string_table(out, "yyaccidx", accidx, ndfa);
    print_string_table(out, "yyacc", acc, na);
    print_string_table(out, "yystarts", starts, nconds * 2);
    fputs("int yylex(void)\n{\n    static int *yyst; static size_t yystcap;\n    if (!yyin) yyin = stdin;\n    if (!yyout) yyout = stdout;\n", out);
    fputs(local, out);
    fputs("    for (;;) {\n"
          "        if (!yyfill(0)) {\n            if (yywrap()) return 0;\n            continue;\n        }\n"
          "        size_t yylen = 0;\n        int yys = yystarts[(yystart - 1) + yybol];\n"
          "        for (;;) {\n"
          "            if (yylen + 2 > yystcap) { yystcap = yystcap * 2 + 1024; yyst = realloc(yyst, yystcap * sizeof *yyst); if (!yyst) exit(2); }\n"
          "            yyst[yylen] = yys;\n"
          "            if (!yyfill(yylen)) break;\n"
          "            int yyn = yynext[yys * YYNCLASS + yyclass[yybuf[yyhead + yylen]]];\n"
          "            if (yyn < 0) break;\n            yys = yyn; yylen++;\n        }\n"
          "        size_t yypos = yylen;\n        int yyai = yyaccidx[yyst[yypos]];\n"
          "    yyfind:\n"
          "        while (yyacc[yyai] < 0) {\n            if (yypos <= 1) goto yydefault;\n            yyai = yyaccidx[yyst[--yypos]];\n        }\n"
          "        if (!yypos) goto yydefault;\n"
          "        int yyrule = yyacc[yyai];\n        size_t yym = yypos;\n        switch (yyrule) {\n", out);
    for (int r = 0; r < nrules; r++) {
        if (rules[r].trail_tail >= 0) fprintf(out, "        case %d: yym = yypos - %d; break;\n", r, rules[r].trail_tail);
        else if (rules[r].trail_head >= 0) fprintf(out, "        case %d: yym = %d; break;\n", r, rules[r].trail_head);
    }
    fputs("        }\n        size_t yyold = (size_t)yymore_len;\n", out);
    if (array_text) fputs("        if (yyold + yym + 1 > YYLMAX) { fputs(\"lex: token too long\\n\", stderr); exit(2); }\n", out);
    else fputs("        if (yyold + yym + 1 > yytext_cap) { yytext_cap = (yyold + yym + 1) * 2; yytext = realloc(yytext, yytext_cap); if (!yytext) exit(2); }\n", out);
    fputs("        memcpy(yytext + yyold, yybuf + yyhead, yym);\n        yyleng = (int)(yyold + yym);\n        yytext[yyleng] = 0;\n"
          "        int yywasbol = yybol;\n        yyhead += yym;\n        if (yym) yybol = yybuf[yyhead - 1] == '\\n';\n        yymore_flag = 0;\n"
          "        switch (yyrule) {\n", out);
    for (int r = 0; r < nrules; r++) {
        fprintf(out, "        case %d:\n", r);
        if (rules[r].action) fprintf(out, "%s\n            break;\n", rules[r].action);
    }
    fputs("        }\n        yymore_len = yymore_flag ? yyleng : 0;\n        continue;\n"
          "        if (0) goto yyreject;\n"
          "    yyreject:             /* give the text back and take the next candidate */\n"
          "        yyhead -= yym; yybol = yywasbol; yyai++;\n        goto yyfind;\n"
          "    yydefault:            /* copy one unmatched character to the output */\n"
          "        {\n            int yyc = input();\n            if (yyc) putc(yyc, yyout);\n            yymore_len = 0;\n        }\n"
          "    }\n}\n", out);
    fputs(tail, out);
    if (ferror(out) || (out != stdout && fclose(out))) die(1, "write error");
    if (stats) fprintf(stderr, "%d rules, %d NFA states, %d DFA states, %d character classes\n", nrules, nnfa, ndfa, ncls);
    return finish();
}
