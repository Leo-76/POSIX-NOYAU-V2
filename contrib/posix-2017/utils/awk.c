/* awk: lexer, parser to a syntax tree, and tree-walking interpreter. */
#include "common.h"
#include <math.h>
#include <regex.h>
#include <setjmp.h>
#include <stdarg.h>

/* ======================= values ======================= */
enum { NUM = 1, STR = 2, STRNUM = 4 };
typedef struct Val { int type; double n; char *s; size_t len; } Val;
typedef struct Entry { char *key; Val v; struct Entry *next; int dead; } Entry;
typedef struct Array { Entry **tab; size_t size, count; Entry **order; size_t norder, cap; int iter; } Array;
typedef struct Cell { Val v; Array *a; } Cell;       /* a variable: scalar or array */

static void *zalloc(size_t n) { void *p = xrealloc(NULL, n ? n : 1); memset(p, 0, n ? n : 1); return p; }
static void fatal(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    fflush(stdout); fputs("awk: ", stderr); vfprintf(stderr, fmt, ap); fputc('\n', stderr);
    va_end(ap); exit(2);
}
static char *ndup(const char *s, size_t n) { char *r = xrealloc(NULL, n + 1); memcpy(r, s, n); r[n] = 0; return r; }
static void vclear(Val *v) { if (v->type & STR) free(v->s); v->type = 0; v->s = NULL; v->len = 0; v->n = 0; }
static Val vnum(double n) { return (Val){NUM, n, NULL, 0}; }
static Val vstrn(const char *s, size_t n) { return (Val){STR, 0, ndup(s, n), n}; }
static Val vstr(const char *s) { return vstrn(s, strlen(s)); }
static Val vown(char *s) { return (Val){STR, 0, s, strlen(s)}; }
/* does the whole string look like a number? */
static int numeric(const char *s, double *out) {
    const char *p = s;
    while (isspace((unsigned char)*p)) p++;
    const char *q = p + (*p == '+' || *p == '-');
    if (!isdigit((unsigned char)*q) && !(*q == '.' && isdigit((unsigned char)q[1]))) return 0;
    if (*q == '0' && (q[1] == 'x' || q[1] == 'X')) return 0;
    char *e; double d = strtod(p, &e);
    while (isspace((unsigned char)*e)) e++;
    if (*e) return 0;
    *out = d;
    return 1;
}
static Val vinput(const char *s, size_t n) {          /* user input: may be a numeric string */
    Val v = vstrn(s, n);
    if (numeric(v.s, &v.n)) v.type |= STRNUM | NUM;
    return v;
}
static Val vcopy(const Val *v) {
    Val r = *v;
    if (v->type & STR) r.s = ndup(v->s, v->len);
    return r;
}
static double tonum(const Val *v) {
    if (v->type & NUM) return v->n;
    if (!(v->type & STR)) return 0;
    const char *p = v->s;
    while (isspace((unsigned char)*p)) p++;
    const char *q = p + (*p == '+' || *p == '-');
    if (!isdigit((unsigned char)*q) && *q != '.') return 0;
    if (*q == '0' && (q[1] == 'x' || q[1] == 'X')) return 0;
    return strtod(p, NULL);
}

/* ======================= program ======================= */
enum {
    N_NUM, N_STR, N_REGEX, N_VAR, N_LOCAL, N_FIELD, N_INDEX, N_ASSIGN, N_OPASSIGN, N_PREINC, N_POSTINC,
    N_COND, N_OR, N_AND, N_NOT, N_IN, N_MATCH, N_CMP, N_CONCAT, N_ARITH, N_NEG, N_PLUS, N_GETLINE, N_CALL, N_BUILTIN,
    S_EXPR, S_PRINT, S_PRINTF, S_IF, S_WHILE, S_DO, S_FOR, S_FORIN, S_BREAK, S_CONTINUE, S_NEXT, S_NEXTFILE, S_EXIT,
    S_RETURN, S_DELETE, S_BLOCK
};
typedef struct Node {
    int type, op, idx;                 /* idx: global or local slot, or builtin id */
    double num; char *str; regex_t *re;
    struct Node *a, *b, *c, *d;        /* operands */
    struct Node *list, *next;          /* argument or statement lists */
} Node;
typedef struct Func { char *name; char **params; int nparams; Node *body; int defined; } Func;
typedef struct Rule { Node *pat, *pat2, *act; int active; struct Rule *next; } Rule;

static Func funcs[512]; static int nfuncs;
static Rule *rules, **rtail = &rules, *begins, **btail = &begins, *ends, **etail = &ends;
static char **gname; static Cell *globals; static int nglobals, gcap;

static int global(const char *name) {
    for (int i = 0; i < nglobals; i++) if (!strcmp(gname[i], name)) return i;
    if (nglobals == gcap) {
        gcap = gcap * 2 + 64;
        gname = xrealloc(gname, (size_t)gcap * sizeof *gname); globals = xrealloc(globals, (size_t)gcap * sizeof *globals);
    }
    gname[nglobals] = xstrdup(name); memset(&globals[nglobals], 0, sizeof *globals);
    return nglobals++;
}

/* ======================= lexer ======================= */
enum {
    T_EOF = 256, T_NUMBER, T_STRING, T_ERE, T_NAME, T_FUNCNAME, T_BUILTIN, T_NL,
    T_BEGIN, T_END, T_BREAK, T_CONTINUE, T_DELETE, T_DO, T_ELSE, T_EXIT, T_FOR, T_FUNCTION, T_IF, T_IN, T_NEXT,
    T_NEXTFILE, T_PRINT, T_PRINTF, T_RETURN, T_WHILE, T_GETLINE,
    T_ADDA, T_SUBA, T_MULA, T_DIVA, T_MODA, T_POWA, T_OR, T_AND, T_NOMATCH, T_EQ, T_NE, T_LE, T_GE, T_INC, T_DEC, T_APPEND
};
static const char *const bnames[] = {"atan2", "close", "cos", "exp", "fflush", "gsub", "index", "int", "length", "log", "match",
    "rand", "sin", "split", "sprintf", "sqrt", "srand", "sub", "substr", "system", "tolower", "toupper", NULL};
enum { B_ATAN2, B_CLOSE, B_COS, B_EXP, B_FFLUSH, B_GSUB, B_INDEX, B_INT, B_LENGTH, B_LOG, B_MATCH, B_RAND, B_SIN,
       B_SPLIT, B_SPRINTF, B_SQRT, B_SRAND, B_SUB, B_SUBSTR, B_SYSTEM, B_TOLOWER, B_TOUPPER };
static const char *src; static int line = 1;
static int tok, lasttok; static char *tokstr; static double toknum;

static int escape(const char **p) {      /* *p points after a backslash */
    int c = (unsigned char)*(*p)++;
    switch (c) {
    case 'n': return '\n'; case 't': return '\t'; case 'r': return '\r'; case 'b': return '\b';
    case 'f': return '\f'; case 'v': return '\v'; case 'a': return '\a';
    }
    if (c >= '0' && c <= '7') {
        int v = c - '0';
        for (int i = 0; i < 2 && **p >= '0' && **p <= '7'; i++) v = v * 8 + *(*p)++ - '0';
        return v;
    }
    return c;
}
static char *unescape(const char *s) {   /* for -F, -v and assignment operands */
    char *r = xrealloc(NULL, strlen(s) + 1), *o = r;
    while (*s) {
        if (*s == '\\' && s[1]) { s++; if (*s != '"' && *s != '\\' && !strchr("ntrbfva01234567/", *s)) *o++ = '\\'; *o++ = (char)escape(&s); }
        else *o++ = *s++;
    }
    *o = 0;
    return r;
}
static int isvalue_end(int t) {
    return t == T_NUMBER || t == T_STRING || t == T_NAME || t == ')' || t == ']' || t == T_INC || t == T_DEC || t == T_BUILTIN;
}
static void next(void) {
    lasttok = tok;
    for (;;) {
        while (*src == ' ' || *src == '\t' || *src == '\r') src++;
        if (*src == '\\' && src[1] == '\n') { src += 2; line++; continue; }
        if (*src == '#') { while (*src && *src != '\n') src++; continue; }
        break;
    }
    if (!*src) { tok = T_EOF; return; }
    char c = *src;
    if (c == '\n') { src++; line++; tok = T_NL; return; }
    if (isdigit((unsigned char)c) || (c == '.' && isdigit((unsigned char)src[1]))) {
        char *e; toknum = strtod(src, &e);
        if (c == '0' && (src[1] == 'x' || src[1] == 'X')) toknum = 0, e = (char *)src + 1;
        src = e; tok = T_NUMBER; return;
    }
    if (isalpha((unsigned char)c) || c == '_') {
        const char *s = src;
        while (isalnum((unsigned char)*src) || *src == '_') src++;
        free(tokstr); tokstr = ndup(s, (size_t)(src - s));
        static const struct { const char *k; int t; } kw[] = {{"BEGIN", T_BEGIN}, {"END", T_END}, {"break", T_BREAK},
            {"continue", T_CONTINUE}, {"delete", T_DELETE}, {"do", T_DO}, {"else", T_ELSE}, {"exit", T_EXIT}, {"for", T_FOR},
            {"function", T_FUNCTION}, {"if", T_IF}, {"in", T_IN}, {"next", T_NEXT}, {"nextfile", T_NEXTFILE},
            {"print", T_PRINT}, {"printf", T_PRINTF}, {"return", T_RETURN}, {"while", T_WHILE}, {"getline", T_GETLINE}};
        for (size_t i = 0; i < sizeof kw / sizeof *kw; i++) if (!strcmp(kw[i].k, tokstr)) { tok = kw[i].t; return; }
        for (int i = 0; bnames[i]; i++) if (!strcmp(bnames[i], tokstr)) { tok = T_BUILTIN; toknum = i; return; }
        tok = *src == '(' ? T_FUNCNAME : T_NAME;
        return;
    }
    if (c == '"') {
        size_t n = 0, cap = 32; char *s = xrealloc(NULL, cap);
        for (src++; *src != '"';) {
            if (!*src || *src == '\n') fatal("line %d: unterminated string", line);
            if (n + 3 > cap) s = xrealloc(s, cap *= 2);
            if (*src == '\\') { src++; if (*src == '\n') { src++; continue; } s[n++] = (char)escape(&src); }
            else s[n++] = *src++;
        }
        src++; s[n] = 0; free(tokstr); tokstr = s; tok = T_STRING; return;
    }
    if (c == '/' && !isvalue_end(lasttok)) {
        size_t n = 0, cap = 32; char *s = xrealloc(NULL, cap);
        int inclass = 0;
        for (src++; *src != '/' || inclass;) {
            if (!*src || *src == '\n') fatal("line %d: unterminated regular expression", line);
            if (n + 4 > cap) s = xrealloc(s, cap *= 2);
            if (*src == '\\' && src[1]) {
                if (src[1] == '/') { s[n++] = '/'; src += 2; continue; }
                if (strchr("ntrfvab01234567", src[1])) { src++; s[n++] = (char)escape(&src); continue; }
                s[n++] = *src++;
            } else if (*src == '[' && !inclass) { inclass = 1; s[n++] = *src++; if (*src == '^') s[n++] = *src++; if (*src == ']') s[n++] = *src++; continue; }
            else if (*src == ']') inclass = 0;
            s[n++] = *src++;
        }
        src++; s[n] = 0; free(tokstr); tokstr = s; tok = T_ERE; return;
    }
    static const struct { const char *s; int t; } ops[] = {
        {"**=", T_POWA}, {"+=", T_ADDA}, {"-=", T_SUBA}, {"*=", T_MULA}, {"/=", T_DIVA}, {"%=", T_MODA}, {"^=", T_POWA},
        {"**", '^'}, {"||", T_OR}, {"&&", T_AND}, {"!~", T_NOMATCH}, {"==", T_EQ}, {"!=", T_NE}, {"<=", T_LE}, {">=", T_GE},
        {"++", T_INC}, {"--", T_DEC}, {">>", T_APPEND}};
    for (size_t i = 0; i < sizeof ops / sizeof *ops; i++) {
        size_t l = strlen(ops[i].s);
        if (!strncmp(src, ops[i].s, l)) { src += l; tok = ops[i].t; return; }
    }
    if (!strchr("+-*/%^!><=~?:;,{}()[]$|", c)) fatal("line %d: unexpected character '%c'", line, c);
    src++; tok = c;
}

/* ======================= parser ======================= */
static char **locals; static int nlocals;
static Node *node(int type, Node *a, Node *b) { Node *n = zalloc(sizeof *n); n->type = type; n->a = a; n->b = b; return n; }
static void syntax(const char *what) { fatal("line %d: syntax error: %s", line, what); }
static int accept(int t) { if (tok != t) return 0; next(); return 1; }
static void expect(int t, const char *what) { if (!accept(t)) syntax(what); }
static void newlines(void) { while (tok == T_NL) next(); }
static Node *expr(int noin_gt);
static Node *statement(void);
static regex_t *compile(const char *s) {
    regex_t *re = xrealloc(NULL, sizeof *re);
    if (regcomp(re, s, REG_EXTENDED)) fatal("bad regular expression: %s", s);
    return re;
}
static Node *variable(const char *name) {
    for (int i = 0; i < nlocals; i++) if (!strcmp(locals[i], name)) { Node *n = node(N_LOCAL, 0, 0); n->idx = i; return n; }
    Node *n = node(N_VAR, 0, 0); n->idx = global(name); return n;
}
static int islvalue(Node *n) { return n->type == N_VAR || n->type == N_LOCAL || n->type == N_FIELD || n->type == N_INDEX; }

/* noin_gt: inside print arguments, where > and | are redirections */
static Node *exprlist(int gt) {
    Node *head = NULL, **tail = &head;
    do { newlines(); *tail = expr(gt); tail = &(*tail)->next; } while (accept(','));
    return head;
}
static Node *primary(int gt);
static Node *lvalue_primary(void) {
    if (tok == T_NAME) {
        char *name = xstrdup(tokstr); next();
        Node *v = variable(name);
        free(name);
        if (accept('[')) {
            Node *n = node(N_INDEX, v, NULL);
            n->list = exprlist(0); expect(']', "expected ]");
            return n;
        }
        return v;
    }
    if (accept('$')) { Node *n = node(N_FIELD, 0, 0); n->a = primary(0); return n; }
    return NULL;
}
static int starts_lvalue(void) { return tok == T_NAME || tok == '$'; }
static Node *getline_expr(Node *cmd, int gt) {
    Node *n = node(N_GETLINE, cmd, NULL);      /* a: command, b: variable, c: file */
    next();
    if (starts_lvalue()) n->b = lvalue_primary();
    if (!cmd && accept('<')) n->c = primary(gt);
    return n;
}
static Node *primary(int gt) {
    Node *n;
    switch (tok) {
    case T_NUMBER: n = node(N_NUM, 0, 0); n->num = toknum; next(); return n;
    case T_STRING: n = node(N_STR, 0, 0); n->str = xstrdup(tokstr); next(); return n;
    case T_ERE: n = node(N_REGEX, 0, 0); n->re = compile(tokstr); n->str = xstrdup(tokstr); next(); return n;
    case '(': {
        next();
        n = exprlist(0); expect(')', "expected )");
        if (n->next) {                      /* (i, j) in array, or a print list */
            Node *g = node(N_CONCAT, 0, 0); g->list = n; g->op = 1; return g;
        }
        Node *p = node(N_PLUS, n, 0); p->op = 1;        /* parenthesized marker */
        return p;
    }
    case '!': next(); newlines(); return node(N_NOT, expr(100 + gt), 0);
    case '-': next(); return node(N_NEG, expr(100 + gt), 0);
    case '+': next(); return node(N_PLUS, expr(100 + gt), 0);
    case T_INC: case T_DEC: {
        int op = tok == T_INC ? 1 : -1; next();
        Node *v = lvalue_primary();
        if (!v) syntax("++ needs a variable");
        n = node(N_PREINC, v, 0); n->op = op; return n;
    }
    case T_GETLINE: return getline_expr(NULL, gt);
    case T_BUILTIN: {
        n = node(N_BUILTIN, 0, 0); n->idx = (int)toknum; next();
        if (accept('(')) {
            if (tok != ')') n->list = exprlist(0);
            expect(')', "expected )");
        } else if (n->idx != B_LENGTH) syntax("builtin needs parentheses");
        return n;
    }
    case T_FUNCNAME: {
        n = node(N_CALL, 0, 0);
        int i = 0; while (i < nfuncs && strcmp(funcs[i].name, tokstr)) i++;
        if (i == nfuncs) { if (nfuncs == 512) syntax("too many functions"); funcs[nfuncs++].name = xstrdup(tokstr); }
        n->idx = i; next();
        expect('(', "expected (");
        newlines();
        if (tok != ')') n->list = exprlist(0);
        expect(')', "expected )");
        return n;
    }
    case T_NAME: case '$': {
        n = lvalue_primary();
        if (tok == T_INC || tok == T_DEC) { Node *p = node(N_POSTINC, n, 0); p->op = tok == T_INC ? 1 : -1; next(); return p; }
        return n;
    }
    }
    syntax("unexpected token");
    return NULL;
}
/* binary operator precedence climbing */
enum { P_ASSIGN = 1, P_COND, P_OR, P_AND, P_IN, P_MATCH, P_CMP, P_PIPE, P_CONCAT, P_ADD, P_MUL, P_UNARY, P_POW };
static Node *binary(int min, int gt);
static Node *expr(int flag) {
    if (flag >= 100) return binary(P_POW, flag - 100);       /* operand of a unary operator */
    return binary(P_ASSIGN, flag);
}
static int starts_concat(void) {
    switch (tok) {
    case T_NUMBER: case T_STRING: case T_NAME: case T_FUNCNAME: case T_BUILTIN: case '$': case '(': case '!': case T_INC: case T_DEC: return 1;
    }
    return 0;
}
static Node *binary(int min, int gt) {
    Node *l = primary(gt);
    for (;;) {
        Node *n;
        if (min <= P_POW && tok == '^') { next(); newlines(); n = node(N_ARITH, l, binary(P_POW, gt)); n->op = '^'; l = n; continue; }
        if (min >= P_POW) return l;
        if (tok == '*' || tok == '/' || tok == '%') {
            if (min > P_MUL) return l;
            int op = tok; next(); newlines(); n = node(N_ARITH, l, binary(P_MUL + 1, gt)); n->op = op; l = n;
        } else if (tok == '+' || tok == '-') {
            if (min > P_ADD) return l;
            int op = tok; next(); newlines(); n = node(N_ARITH, l, binary(P_ADD + 1, gt)); n->op = op; l = n;
        } else if (tok == '=' || (tok >= T_ADDA && tok <= T_POWA)) {
            if (!islvalue(l)) return l;                 /* a && b = c parses as a && (b = c) */
            int op = tok; next(); newlines();
            n = node(op == '=' ? N_ASSIGN : N_OPASSIGN, l, binary(P_ASSIGN, gt));
            n->op = op == T_ADDA ? '+' : op == T_SUBA ? '-' : op == T_MULA ? '*' : op == T_DIVA ? '/' : op == T_MODA ? '%' : '^';
            l = n;
        } else if (starts_concat()) {
            if (min > P_CONCAT) return l;
            n = node(N_CONCAT, l, binary(P_CONCAT + 1, gt)); l = n;
        } else if (tok == '<' || tok == T_LE || tok == T_EQ || tok == T_NE || tok == T_GE || (tok == '>' && !gt)) {
            if (min > P_CMP) return l;
            int op = tok; next(); newlines(); n = node(N_CMP, l, binary(P_CMP + 1, gt)); n->op = op; l = n;
        } else if (tok == '|' && !gt) {
            if (min > P_PIPE) return l;
            next();
            if (tok != T_GETLINE) syntax("expected getline after |");
            l = getline_expr(l, gt);
        } else if (tok == '~' || tok == T_NOMATCH) {
            if (min > P_MATCH) return l;
            int neg = tok == T_NOMATCH; next(); newlines(); n = node(N_MATCH, l, binary(P_MATCH + 1, gt)); n->op = neg; l = n;
        } else if (tok == T_IN) {
            if (min > P_IN) return l;
            next();
            if (tok != T_NAME) syntax("expected array name after in");
            n = node(N_IN, l, variable(tokstr)); next(); l = n;
        } else if (tok == T_AND) {
            if (min > P_AND) return l;
            next(); newlines(); l = node(N_AND, l, binary(P_AND + 1, gt));
        } else if (tok == T_OR) {
            if (min > P_OR) return l;
            next(); newlines(); l = node(N_OR, l, binary(P_OR + 1, gt));
        } else if (tok == '?') {
            if (min > P_COND) return l;
            next(); newlines();
            n = node(N_COND, l, binary(P_ASSIGN, gt)); newlines();
            expect(':', "expected :"); newlines();
            n->c = binary(P_COND, gt); l = n;
        } else return l;
    }
}
static Node *block(void) {
    expect('{', "expected {");
    Node *b = node(S_BLOCK, 0, 0), **tail = &b->list;
    for (;;) {
        while (tok == T_NL || tok == ';') next();
        if (accept('}')) return b;
        *tail = statement(); tail = &(*tail)->next;
    }
}
static void terminator(void) {
    if (tok == ';' || tok == T_NL) { next(); return; }
    if (tok != '}' && tok != T_EOF) syntax("expected ; or newline");
}
static Node *simple_statement(void) {
    if (tok == T_PRINT || tok == T_PRINTF) {
        Node *n = node(tok == T_PRINT ? S_PRINT : S_PRINTF, 0, 0);
        next();
        if (tok != ';' && tok != T_NL && tok != '}' && tok != '>' && tok != T_APPEND && tok != '|' && tok != T_EOF) {
            n->list = expr(1);
            Node **tail = &n->list->next;
            while (accept(',')) { newlines(); *tail = expr(1); tail = &(*tail)->next; }
            if (!n->list->next && n->list->type == N_CONCAT && n->list->op == 1) n->list = n->list->list;   /* print(a, b) */
        }
        if (tok == '>' || tok == T_APPEND || tok == '|') { n->op = tok; next(); n->a = expr(0); }
        return n;
    }
    if (accept(T_DELETE)) {
        if (tok != T_NAME) syntax("expected array name");
        Node *v = variable(tokstr); next();
        Node *n = node(S_DELETE, v, 0);
        if (accept('[')) { n->list = exprlist(0); expect(']', "expected ]"); }
        return n;
    }
    return node(S_EXPR, expr(0), 0);
}
static Node *body_or_empty(void) {
    newlines();
    if (accept(';')) return node(S_BLOCK, 0, 0);
    return statement();
}
static Node *statement(void) {
    Node *n;
    if (tok == '{') return block();
    if (accept(';')) return node(S_BLOCK, 0, 0);
    if (accept(T_IF)) {
        expect('(', "expected ("); n = node(S_IF, expr(0), 0); expect(')', "expected )");
        n->b = body_or_empty();
        while (tok == T_NL || tok == ';') next();
        if (accept(T_ELSE)) n->c = body_or_empty();
        return n;                                /* separators already consumed */
    }
    if (accept(T_WHILE)) {
        expect('(', "expected ("); n = node(S_WHILE, expr(0), 0); expect(')', "expected )");
        n->b = body_or_empty();
        return n;
    }
    if (accept(T_DO)) {
        n = node(S_DO, 0, 0);
        n->b = body_or_empty();
        while (tok == T_NL || tok == ';') next();
        expect(T_WHILE, "expected while"); expect('(', "expected ("); n->a = expr(0); expect(')', "expected )");
        terminator();
        return n;
    }
    if (accept(T_FOR)) {
        expect('(', "expected (");
        Node *init = NULL;
        if (tok != ';') init = simple_statement();
        if (init && init->type == S_EXPR && init->a->type == N_IN && tok == ')') {
            next();
            n = node(S_FORIN, init->a->a, init->a->b);
            if (!islvalue(n->a)) syntax("bad for-in");
            n->c = body_or_empty();
            return n;
        }
        n = node(S_FOR, init, 0);
        expect(';', "expected ;"); newlines();
        if (tok != ';') n->b = expr(0);
        expect(';', "expected ;"); newlines();
        if (tok != ')') n->c = simple_statement();
        expect(')', "expected )");
        n->d = body_or_empty();
        return n;
    }
    if (accept(T_BREAK)) n = node(S_BREAK, 0, 0);
    else if (accept(T_CONTINUE)) n = node(S_CONTINUE, 0, 0);
    else if (accept(T_NEXT)) n = node(S_NEXT, 0, 0);
    else if (accept(T_NEXTFILE)) n = node(S_NEXTFILE, 0, 0);
    else if (tok == T_EXIT || tok == T_RETURN) {
        n = node(tok == T_EXIT ? S_EXIT : S_RETURN, 0, 0);
        next();
        if (tok != ';' && tok != T_NL && tok != '}' && tok != T_EOF) n->a = expr(0);
    } else n = simple_statement();
    terminator();
    return n;
}
static void program(const char *text) {
    src = text; tok = 0;
    next();
    for (;;) {
        while (tok == T_NL || tok == ';') next();
        if (tok == T_EOF) break;
        if (accept(T_FUNCTION)) {
            if (tok != T_NAME && tok != T_FUNCNAME) syntax("expected function name");
            int i = 0; while (i < nfuncs && strcmp(funcs[i].name, tokstr)) i++;
            if (i == nfuncs) funcs[nfuncs++].name = xstrdup(tokstr);
            Func *f = &funcs[i];
            if (f->defined) syntax("function redefined");
            next(); expect('(', "expected (");
            char **params = NULL; int np = 0;
            while (tok == T_NAME) {
                params = xrealloc(params, (size_t)(np + 1) * sizeof *params);
                params[np++] = xstrdup(tokstr); next();
                if (!accept(',')) break;
                newlines();
            }
            expect(')', "expected )"); newlines();
            locals = params; nlocals = np;
            f->params = params; f->nparams = np; f->defined = 1;
            f->body = block();
            nlocals = 0; locals = NULL;
            continue;
        }
        Rule *r = zalloc(sizeof *r);
        if (accept(T_BEGIN)) { newlines(); r->act = block(); *btail = r; btail = &r->next; continue; }
        if (accept(T_END)) { newlines(); r->act = block(); *etail = r; etail = &r->next; continue; }
        if (tok != '{') {
            r->pat = expr(0);
            if (accept(',')) { newlines(); r->pat2 = expr(0); }
        }
        if (tok == '{') r->act = block();
        else if (tok != T_NL && tok != ';' && tok != T_EOF) syntax("expected action");
        *rtail = r; rtail = &r->next;
    }
}

/* ======================= arrays ======================= */
static size_t hash(const char *s) { size_t h = 5381; while (*s) h = h * 33 + (unsigned char)*s++; return h; }
static Array *newarray(void) { Array *a = zalloc(sizeof *a); a->size = 16; a->tab = zalloc(16 * sizeof *a->tab); return a; }
static Entry *lookup(Array *a, const char *key, int create) {
    size_t h = hash(key);
    for (Entry *e = a->tab[h % a->size]; e; e = e->next) if (!strcmp(e->key, key)) return e;
    if (!create) return NULL;
    if (a->count >= a->size) {
        size_t ns = a->size * 4; Entry **t = zalloc(ns * sizeof *t);
        for (size_t i = 0; i < a->size; i++) for (Entry *e = a->tab[i], *n; e; e = n) { n = e->next; size_t k = hash(e->key) % ns; e->next = t[k]; t[k] = e; }
        free(a->tab); a->tab = t; a->size = ns;
    }
    Entry *e = zalloc(sizeof *e);
    e->key = xstrdup(key); e->next = a->tab[h % a->size]; a->tab[h % a->size] = e; a->count++;
    if (a->norder == a->cap) {
        if (!a->iter) {                       /* compact deleted entries before growing */
            size_t k = 0;
            for (size_t i = 0; i < a->norder; i++) { if (a->order[i]->dead) { free(a->order[i]->key); free(a->order[i]); } else a->order[k++] = a->order[i]; }
            a->norder = k;
        }
        if (a->norder * 2 >= a->cap) a->order = xrealloc(a->order, (a->cap = a->cap * 2 + 16) * sizeof *a->order);
    }
    a->order[a->norder++] = e;
    return e;
}
static void delete(Array *a, const char *key) {
    Entry **p = &a->tab[hash(key) % a->size];
    while (*p && strcmp((*p)->key, key)) p = &(*p)->next;
    if (*p) { Entry *e = *p; *p = e->next; e->dead = 1; vclear(&e->v); a->count--; }
}
static void clear(Array *a) {
    for (size_t i = 0; i < a->norder; i++) if (!a->order[i]->dead) delete(a, a->order[i]->key);
}

/* ======================= records and fields ======================= */
static char *record; static size_t reclen;
static Val *fields; static int nf, fcap, split_done = 1, rec_dirty;
static int V_NF, V_NR, V_FNR, V_FS, V_RS, V_OFS, V_ORS, V_OFMT, V_CONVFMT, V_SUBSEP, V_FILENAME, V_RSTART, V_RLENGTH, V_ARGC, V_ARGV, V_ENVIRON;
static const char *tostr(Val *v);
static const char *gstr(int idx) { return tostr(&globals[idx].v); }
static void setg(int idx, Val v) { vclear(&globals[idx].v); globals[idx].v = v; }

static const char *fmtnum(double d, const char *fmt, char *buf, size_t n) {
    if (d == floor(d) && isfinite(d)) snprintf(buf, n, "%.0f", d == 0 ? 0 : d);
    else if (isinf(d)) snprintf(buf, n, d > 0 ? "+inf" : "-inf");
    else if (isnan(d)) snprintf(buf, n, signbit(d) ? "-nan" : "+nan");
    else snprintf(buf, n, fmt, d);
    return buf;
}
/* string value, converting a number with CONVFMT */
static const char *tostr(Val *v) {
    if (v->type & STR) return v->s;
    if (!(v->type & NUM)) return "";
    char buf[512];
    const char *cf = v == &globals[V_CONVFMT].v ? "%.6g" : globals[V_CONVFMT].v.type & STR ? globals[V_CONVFMT].v.s : "%.6g";
    fmtnum(v->n, cf, buf, sizeof buf);
    v->len = strlen(buf); v->s = ndup(buf, v->len);
    if (v->n == floor(v->n)) v->type |= STR;            /* integers do not depend on CONVFMT */
    else { static char *ring[16]; static int at; free(ring[at]); ring[at] = v->s; v->s = NULL; const char *r = ring[at]; at = (at + 1) % 16; return r; }
    return v->s;
}

typedef struct { regex_t re; char *src; } Cached;
static regex_t *dynre(const char *s) {
    static Cached c[32]; static int at;
    for (int i = 0; i < 32; i++) if (c[i].src && !strcmp(c[i].src, s)) return &c[i].re;
    if (c[at].src) { regfree(&c[at].re); free(c[at].src); }
    if (regcomp(&c[at].re, s, REG_EXTENDED)) fatal("bad regular expression: %s", s);
    c[at].src = xstrdup(s);
    regex_t *r = &c[at].re;
    at = (at + 1) % 32;
    return r;
}
/* split s by separator sep (awk rules); calls put for each piece. Returns the count. */
static int split(const char *s, const char *sep, regex_t *re, void (*put)(void *, int, const char *, size_t), void *ctx) {
    int n = 0;
    if (!*s) return 0;
    if (!re && !strcmp(sep, " ")) {
        for (;;) {
            while (*s == ' ' || *s == '\t' || *s == '\n') s++;
            if (!*s) return n;
            const char *e = s;
            while (*e && *e != ' ' && *e != '\t' && *e != '\n') e++;
            put(ctx, ++n, s, (size_t)(e - s)); s = e;
        }
    }
    if (!re && !*sep) { for (; *s; s++) put(ctx, ++n, s, 1); return n; }
    int paragraph = !*gstr(V_RS);
    if (!re && strlen(sep) == 1 && !paragraph) {
        for (;;) {
            const char *e = strchr(s, *sep);
            put(ctx, ++n, s, e ? (size_t)(e - s) : strlen(s));
            if (!e) return n;
            s = e + 1;
        }
    }
    if (!re) {
        if (strlen(sep) == 1) {          /* newline also separates in paragraph mode */
            for (;;) {
                const char *e = s; while (*e && *e != *sep && *e != '\n') e++;
                put(ctx, ++n, s, (size_t)(e - s));
                if (!*e) return n;
                s = e + 1;
            }
        }
        re = dynre(sep);
    }
    const char *start = s, *scan = s;
    regmatch_t m;
    while (*scan && !regexec(re, scan, 1, &m, scan != s ? REG_NOTBOL : 0)) {
        if (m.rm_eo == m.rm_so) { if (!scan[m.rm_so] || !scan[m.rm_so + 1]) break; scan += m.rm_so + 1; continue; }
        put(ctx, ++n, start, (size_t)(scan + m.rm_so - start));
        scan += m.rm_eo; start = scan;
        if (!*scan) break;
    }
    put(ctx, ++n, start, strlen(start));
    return n;
}
static void growfields(int n) {
    if (n >= fcap) {
        int c = n * 2 + 16;
        fields = xrealloc(fields, (size_t)c * sizeof *fields);
        memset(fields + fcap, 0, (size_t)(c - fcap) * sizeof *fields);
        fcap = c;
    }
}
static void putfield(void *ctx, int i, const char *s, size_t n) { (void)ctx; growfields(i); vclear(&fields[i]); fields[i] = vinput(s, n); }
static char *splitfs;                          /* FS in effect when the record was read */
static void splitrec(void) {
    if (split_done) return;
    split_done = 1;
    nf = split(record, splitfs, NULL, putfield, NULL);
    setg(V_NF, vnum(nf));
}
static void setrecord(const char *s, size_t n) {
    char *r = ndup(s, n);
    free(record); record = r; reclen = n;
    split_done = 0; rec_dirty = 0;
    free(splitfs); splitfs = xstrdup(gstr(V_FS));
}
static void rebuild(void) {                     /* recompute $0 from the fields */
    if (!rec_dirty) return;
    rec_dirty = 0;
    const char *ofs = gstr(V_OFS);
    char *r = NULL; size_t len = 0;
    FILE *m = open_memstream(&r, &len);
    for (int i = 1; i <= nf; i++) { if (i > 1) fputs(ofs, m); fputs(tostr(&fields[i]), m); }
    fclose(m);
    free(record); record = r; reclen = len;
}
static void setnf(int n) {
    splitrec();
    if (n < 0) fatal("negative NF");
    growfields(n + 1);
    for (int i = nf + 1; i <= n; i++) { vclear(&fields[i]); fields[i] = vstr(""); }
    nf = n;
    setg(V_NF, vnum(nf));
    rec_dirty = 1; rebuild();
}
static Val getfield(int i) {
    if (i < 0) fatal("negative field number");
    if (!i) { rebuild(); return vinput(record ? record : "", reclen); }
    splitrec();
    return i <= nf ? vcopy(&fields[i]) : vstr("");
}
static void setfield(int i, Val v) {
    if (i < 0) fatal("negative field number");
    const char *s = tostr(&v);
    if (!i) { char *copy = xstrdup(s); vclear(&v); setrecord(copy, strlen(copy)); free(copy); splitrec(); return; }
    splitrec();
    if (i > nf) setnf(i);
    vclear(&fields[i]);
    if (!(v.type & STR)) { v.s = xstrdup(s); v.len = strlen(s); v.type |= STR; }
    fields[i] = v;
    rec_dirty = 1; rebuild();
}

/* ======================= input and output streams ======================= */
typedef struct Stream { char *name; FILE *f; int kind; struct Stream *next; } Stream;   /* kind: '>' '|' '<' 'p' */
static Stream *streams;
static FILE *openstream(const char *name, int kind) {
    for (Stream *s = streams; s; s = s->next)
        if (!strcmp(s->name, name) && (s->kind == kind || (s->kind == '>' && kind == T_APPEND) || (s->kind == T_APPEND && kind == '>'))) return s->f;
    FILE *f;
    fflush(stdout);
    if (kind == '|' || kind == 'p') f = popen(name, kind == '|' ? "w" : "r");
    else if (!strcmp(name, "/dev/stderr") && kind != '<') f = stderr;
    else if (!strcmp(name, "/dev/stdout") && kind != '<') f = stdout;
    else if (!strcmp(name, "-") && kind == '<') f = stdin;
    else f = fopen(name, kind == '<' ? "r" : kind == T_APPEND ? "a" : "w");
    if (!f) return NULL;
    Stream *s = zalloc(sizeof *s);
    s->name = xstrdup(name); s->f = f; s->kind = kind; s->next = streams; streams = s;
    return f;
}
static int closestream(const char *name) {
    int r = -1;
    for (Stream **p = &streams; *p;) {
        Stream *s = *p;
        if (strcmp(s->name, name)) { p = &s->next; continue; }
        if (s->kind == '|' || s->kind == 'p') { int st = pclose(s->f); r = WIFEXITED(st) ? WEXITSTATUS(st) : st; }
        else if (s->f != stdin && s->f != stdout && s->f != stderr) r = fclose(s->f) ? -1 : 0;
        else r = fflush(s->f);
        *p = s->next; free(s->name); free(s);
    }
    return r;
}
/* read one record according to RS; returns 0 at end, -1 on error */
static int readrec(FILE *f, char **buf, size_t *cap, size_t *len) {
    const char *rs = gstr(V_RS);
    size_t n = 0; int c;
    if (!*rs) { while ((c = getc(f)) == '\n') {} if (c != EOF) ungetc(c, f); }
    for (;;) {
        c = getc(f);
        if (c == EOF) { if (!n) return ferror(f) ? -1 : 0; break; }
        if (*rs ? c == (unsigned char)*rs : 0) break;
        if (!*rs && c == '\n') {
            int d = getc(f);
            if (d == '\n' || d == EOF) { while ((d = getc(f)) == '\n') {} if (d != EOF) ungetc(d, f); break; }
            ungetc(d, f);
        }
        if (n + 2 > *cap) *buf = xrealloc(*buf, *cap = *cap * 2 + 256);
        (*buf)[n++] = (char)c;
    }
    if (n + 2 > *cap) *buf = xrealloc(*buf, *cap = *cap * 2 + 256);
    (*buf)[n] = 0; *len = n;
    return 1;
}
static FILE *input_file; static int argi = 1, files_seen, exit_status;
static void assign_operand(const char *arg) {
    const char *eq = strchr(arg, '=');
    char *name = ndup(arg, (size_t)(eq - arg)), *val = unescape(eq + 1);
    setg(global(name), vinput(val, strlen(val)));
    free(name); free(val);
}
static int is_assignment(const char *s) {
    if (!isalpha((unsigned char)*s) && *s != '_') return 0;
    while (isalnum((unsigned char)*s) || *s == '_') s++;
    return *s == '=';
}
static int nextfile(void) {
    for (;;) {
        int argc = (int)tonum(&globals[V_ARGC].v);
        if (argi >= argc) {
            if (files_seen) return 0;
            files_seen = 1; input_file = stdin; setg(V_FILENAME, vstr("-")); setg(V_FNR, vnum(0));
            return 1;
        }
        char key[24]; snprintf(key, sizeof key, "%d", argi++);
        Entry *e = lookup(globals[V_ARGV].a, key, 0);
        const char *name = e ? tostr(&e->v) : "";
        if (!*name) continue;
        if (is_assignment(name)) { assign_operand(name); continue; }
        files_seen = 1;
        input_file = strcmp(name, "-") ? fopen(name, "r") : stdin;
        if (!input_file) fatal("cannot open %s: %s", name, strerror(errno));
        setg(V_FILENAME, vinput(name, strlen(name))); setg(V_FNR, vnum(0));
        return 1;
    }
}
static void closeinput(void) { if (input_file && input_file != stdin) fclose(input_file); input_file = NULL; }
/* next record of the main input */
static int mainrec(char **buf, size_t *cap, size_t *len) {
    for (;;) {
        if (!input_file && !nextfile()) return 0;
        int r = readrec(input_file, buf, cap, len);
        if (r > 0) { setg(V_NR, vnum(tonum(&globals[V_NR].v) + 1)); setg(V_FNR, vnum(tonum(&globals[V_FNR].v) + 1)); return 1; }
        closeinput();
    }
}

/* ======================= interpreter ======================= */
enum { C_NONE, C_BREAK, C_CONTINUE, C_NEXT, C_NEXTFILE, C_EXIT, C_RETURN };
static Cell *frame; static Val retval; static int depth;
static jmp_buf top; static int unwinding;
static Val eval(Node *n);
static int exec(Node *n);

static int truth(Node *n) {
    if (n->type == N_REGEX) { rebuild(); return !regexec(n->re, record ? record : "", 0, NULL, 0); }
    Val v = eval(n);
    int r;
    if ((v.type & (STR | STRNUM)) == STR) r = *v.s != 0;
    else r = (v.type & NUM) && v.n != 0;
    vclear(&v);
    return r;
}
static char *evalstr(Node *n) {
    Val v = eval(n);
    char *s = xstrdup(tostr(&v));
    vclear(&v);
    return s;
}
static double evalnum(Node *n) { Val v = eval(n); double d = tonum(&v); vclear(&v); return d; }
static char *subscript(Node *list) {
    if (!list->next) return evalstr(list);
    char *r = NULL; size_t len = 0;
    FILE *m = open_memstream(&r, &len);
    for (Node *e = list; e; e = e->next) { char *s = evalstr(e); if (e != list) fputs(gstr(V_SUBSEP), m); fputs(s, m); free(s); }
    fclose(m);
    return r;
}
static Cell *cell(Node *v) { return v->type == N_LOCAL ? &frame[v->idx] : &globals[v->idx]; }
static Array *array(Node *v) {
    Cell *c = cell(v);
    if (!c->a) {
        if (c->v.type) fatal("scalar used as array");
        c->a = newarray();
    }
    return c->a;
}
/* a resolved place that can be read and written */
typedef struct { Val *v; int field; } Ref;
static Ref ref(Node *n) {
    if (n->type == N_FIELD) return (Ref){NULL, (int)evalnum(n->a)};
    if (n->type == N_INDEX) {
        char *k = subscript(n->list);
        Entry *e = lookup(array(n->a), k, 1);
        free(k);
        return (Ref){&e->v, 0};
    }
    Cell *c = cell(n);
    if (c->a) fatal("array used as scalar");
    if (c == &globals[V_NF]) splitrec();
    return (Ref){&c->v, 0};
}
static Val get(Ref r) { return r.v ? vcopy(r.v) : getfield(r.field); }
static void put(Ref r, Val v) {          /* takes ownership of v */
    if (!r.v) { setfield(r.field, v); return; }
    vclear(r.v);
    *r.v = v;
    if (r.v == &globals[V_NF].v) setnf((int)tonum(r.v));
}
static double arith(int op, double a, double b) {
    switch (op) {
    case '+': return a + b;
    case '-': return a - b;
    case '*': return a * b;
    case '/': if (b == 0) fatal("division by zero"); return a / b;
    case '%': if (b == 0) fatal("division by zero"); return fmod(a, b);
    default: return pow(a, b);
    }
}
static int compare(Val *a, Val *b) {
    int an = (a->type & NUM) || !a->type, bn = (b->type & NUM) || !b->type;
    /* numeric when both are numbers, numeric strings or uninitialised */
    if ((a->type & STR) && !(a->type & STRNUM)) an = 0;
    if ((b->type & STR) && !(b->type & STRNUM)) bn = 0;
    if (an && bn) { double x = tonum(a), y = tonum(b); return x < y ? -1 : x > y; }
    int r = strcoll(tostr(a), tostr(b));
    return r < 0 ? -1 : r > 0;
}
static regex_t *regarg(Node *n) {
    if (n->type == N_REGEX) return n->re;
    char *s = evalstr(n);
    regex_t *r = dynre(s);
    free(s);
    return r;
}
/* printf-style formatting used by printf and sprintf */
static char *format(Node *args, size_t *outlen) {
    char *out = NULL; size_t len = 0;
    FILE *m = open_memstream(&out, &len);
    char *fmt = evalstr(args);
    Node *a = args->next;
    for (const char *p = fmt; *p; p++) {
        if (*p != '%') { putc(*p, m); continue; }
        if (p[1] == '%') { putc('%', m); p++; continue; }
        char spec[64]; size_t k = 0;
        int star[2], ns = 0;
        spec[k++] = '%';
        for (p++; *p && strchr("-+ #0123456789.*", *p) && k < sizeof spec - 8; p++) {
            spec[k++] = *p;
            if (*p == '*' && ns < 2) { star[ns++] = a ? (int)evalnum(a) : 0; if (a) a = a->next; }
        }
        while (*p && strchr("hlL", *p)) p++;
        if (!*p) { fputs(spec, m); break; }
        char c = *p;
#define OUT(x) (ns == 2 ? fprintf(m, spec, star[0], star[1], x) : ns == 1 ? fprintf(m, spec, star[0], x) : fprintf(m, spec, x))
        if (strchr("diouxXeEfFgGaAcs", c)) {
            Val v = a ? eval(a) : vstr("");
            if (a) a = a->next;
            if (strchr("di", c)) { strcpy(spec + k, "lld"); OUT((long long)tonum(&v)); }
            else if (strchr("ouxX", c)) { spec[k++] = 'l'; spec[k++] = 'l'; spec[k++] = c; spec[k] = 0; double d = tonum(&v); OUT(d < 0 ? (unsigned long long)(long long)d : (unsigned long long)d); }
            else if (c == 's') { spec[k++] = 's'; spec[k] = 0; OUT(tostr(&v)); }
            else if (c == 'c') {
                spec[k++] = 'c'; spec[k] = 0;
                if ((v.type & (NUM | STRNUM)) == NUM) OUT((int)v.n); else if (*tostr(&v)) OUT(*tostr(&v)); else { spec[k - 1] = 's'; OUT(""); }
            } else { spec[k++] = c; spec[k] = 0; OUT(tonum(&v)); }
            vclear(&v);
        } else { spec[k] = 0; fprintf(m, "%s%c", spec, c); }
    }
    free(fmt);
    fclose(m);
    if (outlen) *outlen = len;
    return out;
}
static void putarray(void *ctx, int i, const char *s, size_t n) {
    char key[24]; snprintf(key, sizeof key, "%d", i);
    Entry *e = lookup(ctx, key, 1);
    vclear(&e->v); e->v = vinput(s, n);
}
/* sub and gsub */
static int substitute(Node *args, int global_) {
    regex_t *re = regarg(args);
    char *repl = evalstr(args->next);
    Node *target = args->next->next;
    Ref r = {NULL, 0};
    if (target) {
        while (target->type == N_PLUS && target->op) target = target->a;
        if (!islvalue(target)) fatal("sub: target must be a variable");
        r = ref(target);
    }
    Val old = get(r);
    const char *s = tostr(&old), *p = s;
    char *out = NULL; size_t len = 0;
    FILE *m = open_memstream(&out, &len);
    int count = 0;
    regmatch_t mt;
    const char *lastend = NULL;
    while (!regexec(re, p, 1, &mt, p != s ? REG_NOTBOL : 0)) {
        const char *so = p + mt.rm_so, *eo = p + mt.rm_eo;
        if (so == eo && so == lastend) {       /* no empty match right after a match */
            if (!*p) break;
            putc(*p++, m);
            continue;
        }
        fwrite(p, 1, (size_t)(so - p), m);
        for (const char *q = repl; *q; q++) {
            if (*q == '\\' && q[1] == '&') { putc('&', m); q++; }
            else if (*q == '\\' && q[1] == '\\') { putc('\\', m); q++; }
            else if (*q == '&') fwrite(so, 1, (size_t)(eo - so), m);
            else putc(*q, m);
        }
        count++;
        p = eo; lastend = eo;
        if (!global_) break;
        if (so == eo) { if (!*p) break; putc(*p++, m); }
        if (!*p) { if (regexec(re, p, 1, &mt, REG_NOTBOL) || p == lastend) break; }
    }
    fputs(p, m);
    fclose(m);
    if (count) put(r, (Val){STR, 0, out, len}); else free(out);
    vclear(&old); free(repl);
    return count;
}
/* character index helpers: awk counts characters, not bytes */
static size_t chars(const char *s, size_t bytes) { size_t n = 0; for (size_t i = 0; i < bytes; i++) n += MB_CUR_MAX == 1 || (s[i] & 0xc0) != 0x80; return n; }
static size_t bytes_of(const char *s, size_t nchars) {
    size_t i = 0;
    while (s[i] && nchars) { i++; while (MB_CUR_MAX > 1 && (s[i] & 0xc0) == 0x80) i++; nchars--; }
    return i;
}
static unsigned seed = 0;
static Val builtin(Node *n) {
    Node *a = n->list;
    int argc = 0; for (Node *x = a; x; x = x->next) argc++;
    static const int min[] = {2,1,1,1,0,2,2,1,0,1,2,0,1,2,1,1,0,2,2,1,1,1};
    if (argc < min[n->idx]) fatal("too few arguments to %s", bnames[n->idx]);
    switch (n->idx) {
    case B_ATAN2: { double y = evalnum(a); return vnum(atan2(y, evalnum(a->next))); }
    case B_COS: return vnum(cos(evalnum(a)));
    case B_SIN: return vnum(sin(evalnum(a)));
    case B_EXP: return vnum(exp(evalnum(a)));
    case B_LOG: return vnum(log(evalnum(a)));
    case B_SQRT: return vnum(sqrt(evalnum(a)));
    case B_INT: return vnum(trunc(evalnum(a)));
    case B_RAND: return vnum((double)rand() / ((double)RAND_MAX + 1));
    case B_SRAND: { unsigned old = seed; seed = a ? (unsigned)evalnum(a) : (unsigned)time(NULL); srand(seed); return vnum(old); }
    case B_LENGTH: {
        if (!a) { rebuild(); return vnum((double)chars(record ? record : "", reclen)); }
        Node *x = a;
        if (x->type == N_VAR || x->type == N_LOCAL) { Cell *c = cell(x); if (c->a) return vnum((double)c->a->count); }
        char *s = evalstr(a);
        double r = (double)chars(s, strlen(s));
        free(s);
        return vnum(r);
    }
    case B_INDEX: {
        char *s = evalstr(a), *t = evalstr(a->next), *f = strstr(s, t);
        double r = f ? (double)chars(s, (size_t)(f - s)) + 1 : 0;
        free(s); free(t);
        return vnum(r);
    }
    case B_SUBSTR: {
        char *s = evalstr(a);
        double total = (double)chars(s, strlen(s));
        double m = floor(evalnum(a->next)), len = argc > 2 ? floor(evalnum(a->next->next)) : total + 1;
        if (isnan(m) || m < 1) m = 1;
        double end = m + len;                        /* one past the last position */
        if (end > total + 1) end = total + 1;
        Val r;
        if (end <= m) r = vstr("");
        else { size_t from = bytes_of(s, (size_t)m - 1); r = vstrn(s + from, bytes_of(s + from, (size_t)(end - m))); }
        free(s);
        return r;
    }
    case B_SPLIT: {
        char *s = evalstr(a);
        Node *v = a->next;
        if (v->type != N_VAR && v->type != N_LOCAL) fatal("split: second argument must be an array");
        Array *arr = array(v);
        clear(arr);
        Node *sep = v->next;
        int count;
        if (sep && sep->type == N_REGEX) count = split(s, "", sep->re, putarray, arr);
        else {
            char *fs = sep ? evalstr(sep) : xstrdup(gstr(V_FS));
            count = split(s, fs, NULL, putarray, arr);
            free(fs);
        }
        free(s);
        return vnum(count);
    }
    case B_SUB: return vnum(substitute(a, 0));
    case B_GSUB: return vnum(substitute(a, 1));
    case B_MATCH: {
        char *s = evalstr(a);
        regex_t *re = regarg(a->next);
        regmatch_t m;
        int start = 0, len = -1;
        if (!regexec(re, s, 1, &m, 0)) { start = (int)chars(s, (size_t)m.rm_so) + 1; len = (int)chars(s + m.rm_so, (size_t)(m.rm_eo - m.rm_so)); }
        setg(V_RSTART, vnum(start)); setg(V_RLENGTH, vnum(len));
        free(s);
        return vnum(start);
    }
    case B_SPRINTF: { size_t len; char *s = format(a, &len); return (Val){STR, 0, s, len}; }
    case B_TOLOWER: case B_TOUPPER: {
        char *s = evalstr(a);
        for (char *p = s; *p; p++) if (!(*p & 0x80)) *p = (char)(n->idx == B_TOLOWER ? tolower((unsigned char)*p) : toupper((unsigned char)*p));
        return vown(s);
    }
    case B_SYSTEM: {
        char *s = evalstr(a);
        fflush(NULL);
        int st = system(s);
        free(s);
        return vnum(WIFEXITED(st) ? WEXITSTATUS(st) : WIFSIGNALED(st) ? 256 + WTERMSIG(st) : st);
    }
    case B_CLOSE: { char *s = evalstr(a); int r = closestream(s); free(s); return vnum(r); }
    default: {
        if (!a) return vnum(fflush(NULL) ? -1 : 0);
        char *s = evalstr(a);
        int r = -1;
        if (!*s) r = fflush(NULL) ? -1 : 0;
        else for (Stream *st = streams; st; st = st->next) if (!strcmp(st->name, s) && st->kind != '<' && st->kind != 'p') r = fflush(st->f) ? -1 : 0;
        free(s);
        return vnum(r);
    }
    }
}
static Val call(Node *n) {
    Func *f = &funcs[n->idx];
    if (!f->defined) fatal("function %s is not defined", f->name);
    if (++depth > 20000) fatal("recursion too deep");
    int np = f->nparams;
    Cell *locals_ = zalloc((size_t)np * sizeof *locals_);
    Cell **origin = zalloc((size_t)np * sizeof *origin);
    char *owned = zalloc((size_t)np);
    int i = 0;
    for (Node *a = n->list; a; a = a->next, i++) {
        if (i >= np) { Val v = eval(a); vclear(&v); continue; }
        if (a->type == N_VAR || a->type == N_LOCAL) {
            Cell *c = cell(a);
            if (c->a) { locals_[i].a = c->a; continue; }
            if (!c->v.type) { origin[i] = c; continue; }     /* may become an array in the callee */
        }
        locals_[i].v = eval(a);
    }
    for (int k = 0; k < np; k++) owned[k] = !locals_[k].a;
    Cell *save = frame;
    frame = locals_;
    Val save_ret = retval;
    retval = (Val){0};
    int c = exec(f->body);
    frame = save;
    Val r = retval;
    retval = save_ret;
    for (int k = 0; k < np; k++) {
        vclear(&locals_[k].v);
        if (owned[k] && locals_[k].a) {
            if (origin[k] && !origin[k]->v.type) origin[k]->a = locals_[k].a;
            else { clear(locals_[k].a); free(locals_[k].a->tab); free(locals_[k].a); }
        }
    }
    free(locals_); free(origin); free(owned);
    depth--;
    if (c == C_NEXT || c == C_NEXTFILE || c == C_EXIT) { vclear(&r); unwinding = c; longjmp(top, 1); }
    return r;
}
static Val getline_(Node *n) {
    static char *buf; static size_t cap;
    size_t len;
    int r;
    FILE *f = NULL;
    if (n->a || n->c) {
        char *name = evalstr(n->a ? n->a : n->c);
        f = openstream(name, n->a ? 'p' : '<');
        free(name);
        if (!f) return vnum(-1);
        r = readrec(f, &buf, &cap, &len);
        if (r > 0 && n->a) setg(V_NR, vnum(tonum(&globals[V_NR].v) + 1));
    } else r = mainrec(&buf, &cap, &len);
    if (r > 0) {
        if (n->b) put(ref(n->b), vinput(buf, len));
        else { char *copy = ndup(buf, len); setrecord(copy, len); free(copy); splitrec(); }
    }
    return vnum(r);
}
static Val eval(Node *n) {
    switch (n->type) {
    case N_NUM: return vnum(n->num);
    case N_STR: return vstr(n->str);
    case N_REGEX: return vnum(truth(n));
    case N_VAR: case N_LOCAL: {
        Cell *c = cell(n);
        if (c->a) fatal("array used as scalar");
        if (c == &globals[V_NF]) splitrec();
        return vcopy(&c->v);
    }
    case N_FIELD: return getfield((int)evalnum(n->a));
    case N_INDEX: return get(ref(n));
    case N_ASSIGN: {
        Val v = eval(n->b);
        if (!(v.type & STR) && !v.type) v = vstr("");
        Ref r = ref(n->a);
        Val keep = vcopy(&v);
        put(r, v);
        return keep;
    }
    case N_OPASSIGN: {
        double b = evalnum(n->b);
        Ref r = ref(n->a);
        Val old = get(r);
        double v = arith(n->op, tonum(&old), b);
        vclear(&old);
        put(r, vnum(v));
        return vnum(v);
    }
    case N_PREINC: case N_POSTINC: {
        Ref r = ref(n->a);
        Val old = get(r);
        double a = tonum(&old);
        vclear(&old);
        put(r, vnum(a + n->op));
        return vnum(n->type == N_PREINC ? a + n->op : a);
    }
    case N_COND: return eval(truth(n->a) ? n->b : n->c);
    case N_OR: return vnum(truth(n->a) || truth(n->b));
    case N_AND: return vnum(truth(n->a) && truth(n->b));
    case N_NOT: return vnum(!truth(n->a));
    case N_NEG: return vnum(-evalnum(n->a));
    case N_PLUS: return n->op ? eval(n->a) : vnum(evalnum(n->a));
    case N_ARITH: { double a = evalnum(n->a); return vnum(arith(n->op, a, evalnum(n->b))); }
    case N_IN: {
        char *k = n->a->type == N_CONCAT && n->a->op == 1 ? subscript(n->a->list) : evalstr(n->a);
        int r = lookup(array(n->b), k, 0) != NULL;
        free(k);
        return vnum(r);
    }
    case N_MATCH: {
        char *s = evalstr(n->a);
        Node *p = n->b;
        int r = !regexec(regarg(p), s, 0, NULL, 0);
        free(s);
        return vnum(r != n->op);
    }
    case N_CMP: {
        Val a = eval(n->a), b = eval(n->b);
        int r;
        if (n->op == T_EQ || n->op == T_NE) {
            r = compare(&a, &b) == 0;
            if (n->op == T_NE) r = !r;
        } else {
            int c = compare(&a, &b);
            r = n->op == '<' ? c < 0 : n->op == '>' ? c > 0 : n->op == T_LE ? c <= 0 : c >= 0;
        }
        vclear(&a); vclear(&b);
        return vnum(r);
    }
    case N_CONCAT: {
        if (n->op == 1) fatal("syntax error: unexpected list");
        Val a = eval(n->a), b = eval(n->b);
        const char *x = tostr(&a); size_t xl = strlen(x);
        char *first = ndup(x, xl);
        const char *y = tostr(&b); size_t yl = strlen(y);
        first = xrealloc(first, xl + yl + 1);
        memcpy(first + xl, y, yl + 1);
        vclear(&a); vclear(&b);
        return (Val){STR, 0, first, xl + yl};
    }
    case N_GETLINE: return getline_(n);
    case N_CALL: return call(n);
    case N_BUILTIN: return builtin(n);
    }
    fatal("internal error");
    return vnum(0);
}
static void print(Node *n) {
    FILE *f = stdout;
    if (n->op) {
        char *name = evalstr(n->a);
        f = openstream(name, n->op);
        if (!f) fatal("cannot open %s: %s", name, strerror(errno));
        free(name);
    }
    if (n->type == S_PRINTF) {
        if (!n->list) fatal("printf: missing format");
        size_t len; char *s = format(n->list, &len);
        fwrite(s, 1, len, f);
        free(s);
        return;
    }
    char *text = NULL; size_t len = 0;               /* evaluate every argument before writing */
    FILE *m = open_memstream(&text, &len);
    if (!n->list) { rebuild(); fputs(record ? record : "", m); }
    for (Node *a = n->list; a; a = a->next) {
        if (a != n->list) fputs(gstr(V_OFS), m);
        Val v = eval(a);
        if ((v.type & (NUM | STR | STRNUM)) == NUM) { char buf[512]; fputs(fmtnum(v.n, gstr(V_OFMT), buf, sizeof buf), m); }
        else fputs(tostr(&v), m);
        vclear(&v);
    }
    fputs(gstr(V_ORS), m);
    fclose(m);
    fwrite(text, 1, len, f);
    free(text);
}
static int loopbody(Node *body, int *stop) {
    int c = exec(body);
    *stop = 1;
    if (c == C_BREAK) return C_NONE;
    if (c == C_NONE || c == C_CONTINUE) { *stop = 0; return C_NONE; }
    return c;
}
static int exec(Node *n) {
    int c, stop;
    switch (n->type) {
    case S_BLOCK: for (Node *s = n->list; s; s = s->next) if ((c = exec(s))) return c; return C_NONE;
    case S_EXPR: { Val v = eval(n->a); vclear(&v); return C_NONE; }
    case S_PRINT: case S_PRINTF: print(n); return C_NONE;
    case S_IF: return truth(n->a) ? exec(n->b) : n->c ? exec(n->c) : C_NONE;
    case S_WHILE: while (truth(n->a)) { c = loopbody(n->b, &stop); if (stop) return c; } return C_NONE;
    case S_DO: do { c = loopbody(n->b, &stop); if (stop) return c; } while (truth(n->a)); return C_NONE;
    case S_FOR:
        if (n->a) exec(n->a);
        while (!n->b || truth(n->b)) { c = loopbody(n->d, &stop); if (stop) return c; if (n->c) exec(n->c); }
        return C_NONE;
    case S_FORIN: {
        Array *a = array(n->b);
        size_t count = a->norder;
        a->iter++;
        c = C_NONE;
        for (size_t i = 0; i < count && i < a->norder; i++) {
            if (a->order[i]->dead) continue;
            put(ref(n->a), vinput(a->order[i]->key, strlen(a->order[i]->key)));
            c = loopbody(n->c, &stop);
            if (stop) break;
        }
        a->iter--;
        return c;
    }
    case S_BREAK: return C_BREAK;
    case S_CONTINUE: return C_CONTINUE;
    case S_NEXT: return C_NEXT;
    case S_NEXTFILE: return C_NEXTFILE;
    case S_EXIT: if (n->a) exit_status = (int)evalnum(n->a); return C_EXIT;
    case S_RETURN: { Val v = n->a ? eval(n->a) : (Val){0}; vclear(&retval); retval = v; return C_RETURN; }
    case S_DELETE: {
        Array *a = array(n->a);
        if (!n->list) clear(a);
        else { char *k = subscript(n->list); delete(a, k); free(k); }
        return C_NONE;
    }
    }
    return C_NONE;
}
/* run one action, catching next/exit raised inside functions */
static int run(Rule *r) {
    if (setjmp(top)) { depth = 0; frame = NULL; return unwinding; }
    if (!r->act) { rebuild(); fputs(record, stdout); fputs(gstr(V_ORS), stdout); return C_NONE; }
    return exec(r->act);
}
static int match_rule(Rule *r, int *matched) {
    *matched = 0;
    if (setjmp(top)) { depth = 0; frame = NULL; return unwinding; }
    if (!r->pat) *matched = 1;
    else if (!r->pat2) *matched = truth(r->pat);
    else {
        if (!r->active) r->active = truth(r->pat);
        if (r->active) { *matched = 1; if (truth(r->pat2)) r->active = 0; }
    }
    return C_NONE;
}

int main(int argc, char **argv) {
    prog = "awk";
    setlocale(LC_CTYPE, ""); setlocale(LC_COLLATE, "");
    static const struct { int *idx; const char *name, *value; } init[] = {
        {&V_CONVFMT, "CONVFMT", "%.6g"}, {&V_NF, "NF", NULL}, {&V_NR, "NR", NULL}, {&V_FNR, "FNR", NULL}, {&V_FS, "FS", " "}, {&V_RS, "RS", "\n"},
        {&V_OFS, "OFS", " "}, {&V_ORS, "ORS", "\n"}, {&V_OFMT, "OFMT", "%.6g"}, {&V_SUBSEP, "SUBSEP", "\034"},
        {&V_FILENAME, "FILENAME", ""}, {&V_RSTART, "RSTART", NULL}, {&V_RLENGTH, "RLENGTH", NULL}, {&V_ARGC, "ARGC", NULL},
        {&V_ARGV, "ARGV", NULL}, {&V_ENVIRON, "ENVIRON", NULL}};
    for (size_t i = 0; i < sizeof init / sizeof *init; i++) {
        *init[i].idx = global(init[i].name);
        if (init[i].value) setg(*init[i].idx, vstr(init[i].value));
    }
    setg(V_NR, vnum(0)); setg(V_FNR, vnum(0)); setg(V_NF, vnum(0));
    char *text = NULL; size_t tlen = 0;
    FILE *progtext = open_memstream(&text, &tlen);
    int i = 1, have_f = 0;
    char **assigns = zalloc((size_t)argc * sizeof *assigns); int nassigns = 0;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (!strcmp(argv[i], "--")) { i++; break; }
        char opt = argv[i][1];
        const char *val = argv[i][2] ? argv[i] + 2 : i + 1 < argc ? argv[++i] : NULL;
        if (!val || !strchr("Ffv", opt)) die(2, "usage: awk [-F fs] [-v var=value] program|-f file [argument...]");
        if (opt == 'F') { char *fs = unescape(val); setg(V_FS, vstr(fs)); free(fs); }
        else if (opt == 'v') { if (!is_assignment(val)) die(2, "bad -v assignment: %s", val); assigns[nassigns++] = (char *)val; }
        else {
            FILE *f = strcmp(val, "-") ? fopen(val, "r") : stdin;
            if (!f) die(2, "cannot open %s", val);
            int c; while ((c = getc(f)) != EOF) putc(c, progtext);
            putc('\n', progtext);
            have_f = 1;
        }
    }
    if (!have_f) { if (i >= argc) die(2, "missing program"); fputs(argv[i++], progtext); }
    fclose(progtext);
    program(text);

    globals[V_ARGV].a = newarray(); globals[V_ENVIRON].a = newarray();
    int na = 1;
    putarray(globals[V_ARGV].a, 0, "awk", 3);
    for (; i < argc; i++) putarray(globals[V_ARGV].a, na++, argv[i], strlen(argv[i]));
    setg(V_ARGC, vnum(na));
    extern char **environ;
    for (char **e = environ; *e; e++) {
        char *eq = strchr(*e, '=');
        if (!eq) continue;
        char *k = ndup(*e, (size_t)(eq - *e));
        Entry *x = lookup(globals[V_ENVIRON].a, k, 1);
        vclear(&x->v); x->v = vinput(eq + 1, strlen(eq + 1));
        free(k);
    }
    for (int k = 0; k < nassigns; k++) assign_operand(assigns[k]);

    int c = C_NONE;
    setrecord("", 0);
    for (Rule *r = begins; r && c != C_EXIT; r = r->next) c = run(r);
    if (c != C_EXIT && (rules || ends)) {
        static char *buf; static size_t cap;
        size_t len;
        while (c != C_EXIT && mainrec(&buf, &cap, &len)) {
            setrecord(buf, len);
            for (Rule *r = rules; r; r = r->next) {
                int m;
                c = match_rule(r, &m);
                if (!c && m) c = run(r);
                if (c == C_NEXT || c == C_NEXTFILE || c == C_EXIT) break;
            }
            if (c == C_NEXTFILE) closeinput();
            if (c != C_EXIT) c = C_NONE;
        }
    }
    for (Rule *r = ends; r; r = r->next) if (run(r) == C_EXIT) break;
    int bad = fflush(stdout);
    while (streams) { char *name = xstrdup(streams->name); closestream(name); free(name); }
    return bad ? 2 : exit_status;
}
