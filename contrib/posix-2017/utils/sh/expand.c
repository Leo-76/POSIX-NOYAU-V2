/* Word expansion: tilde, parameters, command substitution, arithmetic, field splitting,
 * pathname expansion and quote removal. */
#include "sh.h"

enum { F_QUOTED = 1, F_SPLIT = 2, F_BREAK = 4, F_QEMPTY = 8 };
typedef struct { char *s; unsigned char *f; size_t n, cap; } Buf;
static void add(Buf *b, int c, int flags) {
    if (b->n + 2 > b->cap) { b->cap = b->cap * 2 + 64; b->s = xrealloc(b->s, b->cap); b->f = xrealloc(b->f, b->cap); }
    b->s[b->n] = (char)c; b->f[b->n++] = (unsigned char)flags; b->s[b->n] = 0;
}
static void adds(Buf *b, const char *s, int flags) { for (; *s; s++) add(b, *s, flags); }
void strs_add(Strs *s, char *w) {
    if (s->n + 2 > s->cap) s->v = xrealloc(s->v, (size_t)(s->cap = s->cap * 2 + 16) * sizeof *s->v);
    s->v[s->n++] = w; s->v[s->n] = NULL;
}

static void walk(Buf *b, const char *s, int quoted, int mode);
enum { M_WORD, M_ASSIGN, M_HERE };

static const char *ifs(void) { const char *v = getvar("IFS"); return v ? v : " \t\n"; }

static char *special(const char *name) {
    char num[32];
    if (isdigit((unsigned char)*name)) {
        int k = atoi(name);
        if (!k) return xstrdup(sh.arg0);
        return k <= sh.npos ? xstrdup(sh.pos[k - 1]) : NULL;
    }
    switch (name[1] ? 0 : *name) {
    case '?': snprintf(num, sizeof num, "%d", sh.status); return xstrdup(num);
    case '#': snprintf(num, sizeof num, "%d", sh.npos); return xstrdup(num);
    case '$': snprintf(num, sizeof num, "%ld", (long)sh.pid); return xstrdup(num);
    case '!': if (!sh.bgpid) return NULL; snprintf(num, sizeof num, "%ld", (long)sh.bgpid); return xstrdup(num);
    case '-': {
        int n = 0;
        const struct { int on; char c; } o[] = {{sh.opt_a,'a'},{sh.opt_b,'b'},{sh.opt_C,'C'},{sh.opt_e,'e'},{sh.opt_f,'f'},{sh.opt_h,'h'},
            {sh.opt_i,'i'},{sh.opt_m,'m'},{sh.opt_n,'n'},{sh.opt_u,'u'},{sh.opt_v,'v'},{sh.opt_x,'x'}};
        for (int i = 0; i < 12; i++) if (o[i].on) num[n++] = o[i].c;
        num[n] = 0; return xstrdup(num);
    }
    }
    const char *v = getvar(name);
    return v ? xstrdup(v) : NULL;
}
/* $@ and $* */
static void all_args(Buf *b, int star, int quoted) {
    int flags = quoted ? F_QUOTED : F_SPLIT;
    const char *sep = ifs();
    for (int i = 0; i < sh.npos; i++) {
        if (i) {
            if (star && quoted) { if (*sep) add(b, *sep, F_QUOTED); }
            else add(b, ' ', F_BREAK);
        }
        if (quoted && !star && !*sh.pos[i]) add(b, 0, F_QEMPTY);
        adds(b, sh.pos[i], flags);
    }
}
static void output(Buf *b, const char *v, int quoted) { adds(b, v, quoted ? F_QUOTED : F_SPLIT); }

static char *sub(const char *s, size_t n) { char *r = xrealloc(NULL, n + 1); memcpy(r, s, n); r[n] = 0; return r; }

/* remove the smallest or largest matching prefix or suffix */
static char *trim(const char *v, const char *pat, int suffix, int longest) {
    size_t n = strlen(v);
    for (size_t k = 0; k <= n; k++) {
        size_t len = longest ? n - k : k;
        const char *part = suffix ? v + n - len : v;
        char *t = sub(part, len);
        int hit = !fnmatch(pat, t, 0);
        free(t);
        if (hit) return suffix ? sub(v, n - len) : xstrdup(v + len);
    }
    return xstrdup(v);
}
/* body is the text between ${ and } */
static void braces(Buf *b, const char *body, int quoted) {
    const char *p = body;
    int length = 0;
    if (*p == '#' && p[1] && !strchr(":-=?+%", p[1])) length = 1, p++;
    else if (*p == '#' && p[1] == '#' && !p[2]) length = 1, p++;
    size_t n = 0;
    if (isalpha((unsigned char)*p) || *p == '_') while (isalnum((unsigned char)p[n]) || p[n] == '_') n++;
    else if (isdigit((unsigned char)*p)) while (isdigit((unsigned char)p[n])) n++;
    else if (*p && strchr("@*#?-$!", *p)) n = 1;
    if (!n) shell_error("bad substitution: ${%s}", body);
    char *name = sub(p, n);
    p += n;
    int all = !strcmp(name, "@") || !strcmp(name, "*");
    char *val = all ? NULL : special(name);
    int set = all ? sh.npos > 0 : val != NULL;
    if (length) {
        if (*p) shell_error("bad substitution: ${%s}", body);
        if (!set && sh.opt_u && !all) shell_error("%s: parameter not set", name);
        char num[24]; size_t len = 0;
        if (all) len = (size_t)sh.npos; else for (const char *v = val ? val : ""; *v; v++) len += (*v & 0xc0) != 0x80;
        snprintf(num, sizeof num, "%zu", len);
        output(b, num, quoted);
    } else if (!*p) {
        if (all) all_args(b, *name == '*', quoted);
        else if (val) output(b, val, quoted);
        else if (sh.opt_u) shell_error("%s: parameter not set", name);
    } else {
        int colon = *p == ':';
        if (colon) p++;
        char op = *p++;
        int empty = !set || (colon && !all && !*val);
        if (op == '-' || op == '=' || op == '?' || op == '+') {
            if (op == '+') { if (!empty) walk(b, p, quoted, M_WORD | 16); }
            else if (!empty) { if (all) all_args(b, *name == '*', quoted); else output(b, val, quoted); }
            else if (op == '-') walk(b, p, quoted, M_WORD | 16);
            else if (op == '=') {
                if (!isalpha((unsigned char)*name) && *name != '_') shell_error("%s: cannot assign", name);
                char *w = expand_string(p, 0);
                if (setvar(name, w, 0)) shell_error("%s: read-only", name);
                output(b, w, quoted); free(w);
            } else {
                char *w = expand_string(p, 0);
                shell_error("%s: %s", name, *w ? w : "parameter null or not set");
            }
        } else if (op == '#' || op == '%') {
            int longest = *p == op;
            if (longest) p++;
            if (!set && sh.opt_u) shell_error("%s: parameter not set", name);
            char *pat = expand_pattern(p);
            char *r = trim(val ? val : "", pat, op == '%', longest);
            output(b, r, quoted);
            free(pat); free(r);
        } else shell_error("bad substitution: ${%s}", body);
    }
    free(val); free(name);
}

/* find the '}' closing a ${ that starts at s */
static const char *close_brace(const char *s) {
    for (; *s && *s != '}'; s++) {
        if (*s == '\\' && s[1]) s++;
        else if (*s == '\'') { s++; while (*s && *s != '\'') s++; if (!*s) break; }
        else if (*s == '"') { for (s++; *s && *s != '"'; s++) if (*s == '\\' && s[1]) s++; if (!*s) break; }
        else if (*s == '$' && s[1] == '{') { s = close_brace(s + 2); if (!*s) break; }
        else if (*s == '$' && s[1] == '(') { s = parser_skip_subst(s + 2); if (!*s) break; }
    }
    return s;
}
static void command_output(Buf *b, const char *cmd, int quoted) {
    char *o = command_substitution(cmd);
    output(b, o, quoted);
    free(o);
}
/* s points just after '$'; returns the new position */
static const char *dollar(Buf *b, const char *s, int quoted) {
    if (*s == '{') {
        const char *e = close_brace(s + 1);
        char *body = sub(s + 1, (size_t)(e - s - 1));
        braces(b, body, quoted);
        free(body);
        return *e ? e + 1 : e;
    }
    if (*s == '(') {
        if (s[1] == '(') {                        /* $(( )) if the parentheses close together */
            int depth = 0; const char *e = s + 2;
            for (; *e; e++) {
                if (*e == '(') depth++;
                else if (*e == ')') { if (!depth) break; depth--; }
            }
            if (*e == ')' && e[1] == ')') {
                char *body = sub(s + 2, (size_t)(e - s - 2));
                char *x = expand_heredoc(body);
                char num[24]; snprintf(num, sizeof num, "%lld", arith(x));
                output(b, num, quoted);
                free(x); free(body);
                return e + 2;
            }
        }
        /* the body was delimited by the parser: take up to the final parenthesis */
        const char *e = parser_skip_subst(s + 1);
        char *body = sub(s + 1, (size_t)(e - s - 1));
        command_output(b, body, quoted);
        free(body);
        return *e ? e + 1 : e;
    }
    size_t n = 0;
    if (isalpha((unsigned char)*s) || *s == '_') while (isalnum((unsigned char)s[n]) || s[n] == '_') n++;
    else if (*s && strchr("@*#?-$!0123456789", *s)) n = 1;
    if (!n) { add(b, '$', quoted ? F_QUOTED : 0); return s; }
    char *name = sub(s, n);
    if (*name == '@' || *name == '*') all_args(b, *name == '*', quoted);
    else {
        char *v = special(name);
        if (v) output(b, v, quoted);
        else if (sh.opt_u && !strchr("@*", *name)) shell_error("%s: parameter not set", name);
        free(v);
    }
    free(name);
    return s + n;
}
static const char *tilde(Buf *b, const char *s, int assign) {
    size_t n = 1;
    while (s[n] && s[n] != '/' && !(assign && s[n] == ':')) { if (strchr("'\"\\$`", s[n])) return s; n++; }
    char *user = sub(s + 1, n - 1);
    const char *dir = NULL;
    if (!*user) dir = getvar("HOME");
    else { struct passwd *p = getpwnam(user); if (p) dir = p->pw_dir; }
    free(user);
    if (!dir) return s;
    adds(b, dir, F_QUOTED);
    return s + n;
}
static void walk(Buf *b, const char *s, int quoted, int mode) {
    int inner = mode & 16;                       /* inside ${x-word} */
    mode &= 15;
    int assign = mode == M_ASSIGN;
    int plain = quoted ? F_QUOTED : inner ? F_SPLIT : 0;
    if (!quoted && mode != M_HERE && *s == '~') s = tilde(b, s, assign);
    while (*s) {
        char c = *s;
        if (c == '\\') {
            if (mode == M_HERE || quoted) {
                if (s[1] && (strchr("$`\\\n", s[1]) || (s[1] == '"' && mode != M_HERE))) { if (s[1] != '\n') add(b, s[1], F_QUOTED); s += 2; }
                else add(b, *s++, F_QUOTED);
            } else {
                if (!s[1]) { add(b, *s++, F_QUOTED); continue; }
                if (s[1] != '\n') add(b, s[1], F_QUOTED);
                s += 2;
            }
        } else if (c == '\'' && !quoted && mode != M_HERE) {
            s++;
            if (*s == '\'') add(b, 0, F_QEMPTY);
            while (*s && *s != '\'') add(b, *s++, F_QUOTED);
            if (*s) s++;
        } else if (c == '"' && mode != M_HERE) {
            /* find the closing quote, stepping over substitutions */
            const char *e = s + 1;
            for (; *e && *e != '"'; e++) {
                if (*e == '\\' && e[1]) e++;
                else if (*e == '$' && e[1] == '(') { e = parser_skip_subst(e + 2); if (!*e) break; }
                else if (*e == '$' && e[1] == '{') { e = close_brace(e + 2); if (!*e) break; }
                else if (*e == '`') { for (e++; *e && *e != '`'; e++) if (*e == '\\' && e[1]) e++; if (!*e) break; }
            }
            char *in = sub(s + 1, (size_t)(e - s - 1));
            if (!*in) add(b, 0, F_QEMPTY);
            else if (strcmp(in, "$@")) add(b, 0, F_QEMPTY);
            walk(b, in, 1, mode);
            free(in);
            s = *e ? e + 1 : e;
        } else if (c == '$') s = dollar(b, s + 1, quoted);
        else if (c == '`') {
            Buf cmd = {0}; add(&cmd, 0, 0); cmd.n = 0; cmd.s[0] = 0;
            for (s++; *s && *s != '`'; s++) {
                if (*s == '\\' && s[1] && (strchr("$`\\", s[1]) || (quoted && s[1] == '"'))) s++;
                add(&cmd, *s, 0);
            }
            if (*s) s++;
            command_output(b, cmd.s, quoted);
            free(cmd.s); free(cmd.f);
        } else {
            add(b, c, plain);
            s++;
            if (assign && c == ':' && !quoted && *s == '~') s = tilde(b, s, assign);
        }
    }
}
static Buf expand(const char *word, int mode) {
    Buf b = {0};
    add(&b, 0, 0); b.n = 0; b.s[0] = 0;
    walk(&b, word, mode == M_HERE, mode);
    return b;
}
static char *join(Buf *b, int pattern) {
    char *r = xrealloc(NULL, b->n * 2 + 1), *o = r;
    for (size_t i = 0; i < b->n; i++) {
        if (b->f[i] & F_QEMPTY) continue;
        if (pattern && (b->f[i] & F_QUOTED) && strchr("*?[]\\-!^", b->s[i])) *o++ = '\\';
        *o++ = b->s[i];
    }
    *o = 0;
    free(b->s); free(b->f);
    return r;
}
char *expand_string(const char *word, int assign) { Buf b = expand(word, assign ? M_ASSIGN : M_WORD); return join(&b, 0); }
char *expand_pattern(const char *word) { Buf b = expand(word, M_WORD); return join(&b, 1); }
char *expand_heredoc(const char *body) { Buf b = expand(body, M_HERE); return join(&b, 0); }

/* one field: pathname expansion, then quote removal */
static void field(Buf *b, size_t from, size_t to, Strs *out) {
    Buf part = {0};
    add(&part, 0, 0); part.n = 0; part.s[0] = 0;
    int magic = 0;
    for (size_t i = from; i < to; i++) {
        add(&part, b->s[i], b->f[i]);
        if (!(b->f[i] & (F_QUOTED | F_QEMPTY)) && strchr("*?[", b->s[i]) && b->s[i]) magic = 1;
    }
    if (magic && !sh.opt_f) {
        Buf copy = {0};
        add(&copy, 0, 0); copy.n = 0; copy.s[0] = 0;
        for (size_t i = 0; i < part.n; i++) add(&copy, part.s[i], part.f[i]);
        char *pat = join(&copy, 1);
        glob_t g;
        if (!glob(pat, 0, NULL, &g)) {
            for (size_t i = 0; i < g.gl_pathc; i++) strs_add(out, xstrdup(g.gl_pathv[i]));
            globfree(&g);
            free(pat); free(part.s); free(part.f);
            return;
        }
        free(pat);
    }
    strs_add(out, join(&part, 0));
}
void expand_fields(const char *word, Strs *out) {
    Buf b = expand(word, M_WORD);
    const char *sep = ifs();
    size_t start = 0, i = 0;
    int pending = 0;                               /* the current field exists */
    while (i < b.n) {
        if (b.f[i] & F_BREAK) {                    /* boundary between "$@" parameters */
            if (pending) field(&b, start, i, out);
            start = ++i; pending = 0;
        } else if ((b.f[i] & F_SPLIT) && b.s[i] && strchr(sep, b.s[i])) {
            int blank = isspace((unsigned char)b.s[i]);
            if (pending) field(&b, start, i, out);
            i++;
            if (blank) {                            /* whitespace may surround one other delimiter */
                while (i < b.n && (b.f[i] & F_SPLIT) && isspace((unsigned char)b.s[i]) && strchr(sep, b.s[i])) i++;
                if (i < b.n && (b.f[i] & F_SPLIT) && b.s[i] && strchr(sep, b.s[i]) && !isspace((unsigned char)b.s[i])) {
                    if (!pending) field(&b, start, start, out);
                    i++; blank = 0;
                }
            } else if (!pending) field(&b, start, start, out);
            while (i < b.n && (b.f[i] & F_SPLIT) && isspace((unsigned char)b.s[i]) && strchr(sep, b.s[i])) i++;
            start = i; pending = 0;
        } else { i++; pending = 1; }
    }
    if (pending) field(&b, start, b.n, out);
    free(b.s); free(b.f);
}

/* ---- arithmetic ---- */
static const char *ap;
static int skipping;              /* inside an unevaluated branch */
static void ws(void) { while (isspace((unsigned char)*ap)) ap++; }
static int op(const char *o) {
    ws();
    size_t n = strlen(o);
    if (strncmp(ap, o, n)) return 0;
    /* do not take a prefix of a longer operator */
    char c = ap[n];
    if (n == 1 && strchr("+-*/%&^|<>=!", *o) && (c == '=' || (c == *o && strchr("&|<>", *o)))) return 0;
    if (n == 2 && (!strcmp(o, "<<") || !strcmp(o, ">>")) && c == '=') return 0;
    ap += n;
    return 1;
}
static long long ternary(void);
static long long assignment(void);
static long long varvalue(const char *name) {
    const char *v = getvar(name);
    if (!v || !*v) { if (!v && sh.opt_u && !skipping) shell_error("%s: parameter not set", name); return 0; }
    char *e;
    long long r = strtoll(v, &e, 0);
    while (isspace((unsigned char)*e)) e++;
    if (*e) shell_error("arithmetic: invalid number: %s", v);
    return r;
}
static long long primary(void) {
    ws();
    if (op("(")) { long long v = assignment(); while (op(",")) v = assignment(); if (!op(")")) shell_error("arithmetic: missing )"); return v; }
    if (isdigit((unsigned char)*ap)) {
        char *e; long long v = (long long)strtoull(ap, &e, 0);
        if (isalnum((unsigned char)*e) || *e == '_') shell_error("arithmetic: invalid number");
        ap = e; return v;
    }
    if (isalpha((unsigned char)*ap) || *ap == '_') {
        size_t n = 0; while (isalnum((unsigned char)ap[n]) || ap[n] == '_') n++;
        char *name = sub(ap, n); ap += n;
        long long v = varvalue(name);
        free(name);
        return v;
    }
    shell_error("arithmetic: syntax error near '%s'", ap);
    return 0;
}
static long long unary(void) {
    ws();
    if (*ap == '+') { ap++; return unary(); }
    if (*ap == '-') { ap++; return (long long)(0 - (unsigned long long)unary()); }
    if (*ap == '~') { ap++; return ~unary(); }
    if (*ap == '!' && ap[1] != '=') { ap++; return !unary(); }
    return primary();
}
typedef unsigned long long U;
static long long apply(const char *o, long long a, long long b) {
    switch (o[0]) {
    case '*': return (long long)((U)a * (U)b);
    case '/': case '%':
        if (!b) { if (skipping) return 0; shell_error("arithmetic: division by zero"); }
        if (b == -1) return o[0] == '/' ? (long long)(0 - (U)a) : 0;
        return o[0] == '/' ? a / b : a % b;
    case '+': return (long long)((U)a + (U)b);
    case '-': return (long long)((U)a - (U)b);
    case '<': if (o[1] == '<') return (long long)((U)a << (b & 63)); return o[1] == '=' ? a <= b : a < b;
    case '>': if (o[1] == '>') return a >> (b & 63); return o[1] == '=' ? a >= b : a > b;
    case '=': return a == b;
    case '!': return a != b;
    case '&': return a & b;
    case '^': return a ^ b;
    default: return a | b;
    }
}
static long long binary(int level) {
    static const char *const ops[][5] = {{"|"}, {"^"}, {"&"}, {"==", "!="}, {"<=", ">=", "<", ">"}, {"<<", ">>"}, {"+", "-"}, {"*", "/", "%"}};
    if (level == 8) return unary();
    long long v = binary(level + 1);
    for (;;) {
        int k = 0;
        for (; k < 5 && ops[level][k]; k++) if (op(ops[level][k])) break;
        if (k == 5 || !ops[level][k]) return v;
        v = apply(ops[level][k], v, binary(level + 1));
    }
}
static long long logand(void) {
    long long v = binary(0);
    while (op("&&")) { if (!v) skipping++; long long r = binary(0); if (!v) skipping--; v = v && r; }
    return v;
}
static long long logor(void) {
    long long v = logand();
    while (op("||")) { if (v) skipping++; long long r = logand(); if (v) skipping--; v = v || r; }
    return v;
}
static long long ternary(void) {
    long long c = logor();
    if (!op("?")) return c;
    if (!c) skipping++;
    long long a = assignment();
    if (!c) skipping--;
    if (!op(":")) shell_error("arithmetic: missing :");
    if (c) skipping++;
    long long b = ternary();
    if (c) skipping--;
    return c ? a : b;
}
static long long assignment(void) {
    ws();
    if (isalpha((unsigned char)*ap) || *ap == '_') {
        const char *start = ap;
        size_t n = 0; while (isalnum((unsigned char)ap[n]) || ap[n] == '_') n++;
        ap += n; ws();
        static const char *const as[] = {"<<=", ">>=", "+=", "-=", "*=", "/=", "%=", "&=", "^=", "|=", "="};
        for (int i = 0; i < 11; i++) {
            size_t l = strlen(as[i]);
            if (strncmp(ap, as[i], l) || (i == 10 && ap[1] == '=')) continue;
            ap += l;
            char *name = sub(start, n);
            long long v = assignment();
            if (i < 10) v = apply(as[i], varvalue(name), v);
            if (!skipping) { char num[24]; snprintf(num, sizeof num, "%lld", v); if (setvar(name, num, 0)) shell_error("%s: read-only", name); }
            free(name);
            return v;
        }
        ap = start;
    }
    return ternary();
}
long long arith(const char *expr) {
    const char *save = ap;
    ap = expr; skipping = 0;
    ws();
    long long v = 0;
    if (*ap) { v = assignment(); while (op(",")) v = assignment(); ws(); if (*ap) shell_error("arithmetic: syntax error near '%s'", ap); }
    ap = save;
    return v;
}
