/* bc: arbitrary-precision calculator language. Numbers are decimal digit strings with a scale. */
#include "common.h"
#include <setjmp.h>

/* ---- numbers: d[0..n-1] least significant first, the lowest `scale` digits are fractional ---- */
typedef struct { int neg, n, scale; unsigned char *d; } Num;
static jmp_buf recover;
static void rt(const char *msg) { fflush(stdout); fprintf(stderr, "bc: %s\n", msg); longjmp(recover, 1); }
static Num mk(int n, int scale) {
    Num r = {0, n > 0 ? n : 1, scale, calloc((size_t)(n > 0 ? n : 1), 1)};
    if (!r.d) die(1, "out of memory");
    return r;
}
static Num copy(Num a) { Num r = mk(a.n, a.scale); memcpy(r.d, a.d, (size_t)a.n); r.neg = a.neg; return r; }
static void drop(Num a) { free(a.d); }
static int iszero(Num a) { for (int i = 0; i < a.n; i++) if (a.d[i]) return 0; return 1; }
static Num norm(Num a) {
    while (a.n > a.scale && a.n > 1 && !a.d[a.n - 1]) a.n--;
    if (iszero(a)) a.neg = 0;
    return a;
}
static Num fromint(long long v) {
    Num r = mk(24, 0);
    unsigned long long u = v < 0 ? 0 - (unsigned long long)v : (unsigned long long)v;
    for (int i = 0; u; i++, u /= 10) r.d[i] = (unsigned char)(u % 10);
    r.neg = v < 0;
    return norm(r);
}
static long long toint(Num a) {
    long long v = 0;
    for (int i = a.n - 1; i >= a.scale; i--) { if (v > 100000000000000000LL) rt("number too large"); v = v * 10 + a.d[i]; }
    return a.neg ? -v : v;
}
/* change the scale, truncating or padding with zeros */
static Num rescale(Num a, int scale) {
    int shift = scale - a.scale;
    Num r = mk(a.n + shift, scale);
    for (int i = 0; i < r.n; i++) { int k = i - shift; r.d[i] = k >= 0 && k < a.n ? a.d[k] : 0; }
    r.neg = a.neg;
    return norm(r);
}
static int cmpmag(Num a, Num b) {
    int s = a.scale > b.scale ? a.scale : b.scale;
    int na = a.n + s - a.scale, nb = b.n + s - b.scale;
    for (int i = (na > nb ? na : nb) - 1; i >= 0; i--) {
        int ka = i - (s - a.scale), kb = i - (s - b.scale);
        int x = ka >= 0 && ka < a.n ? a.d[ka] : 0, y = kb >= 0 && kb < b.n ? b.d[kb] : 0;
        if (x != y) return x - y;
    }
    return 0;
}
static int cmp(Num a, Num b) {
    if (a.neg != b.neg) return a.neg ? -1 : 1;
    int c = cmpmag(a, b);
    return a.neg ? -c : c;
}
static Num addsub(Num a, Num b, int negate_b) {
    int bneg = b.neg ^ negate_b;
    int s = a.scale > b.scale ? a.scale : b.scale;
    int sub = a.neg != bneg, swap = sub && cmpmag(a, b) < 0;
    Num x = swap ? b : a, y = swap ? a : b;
    int nx = x.n + s - x.scale, ny = y.n + s - y.scale;
    Num r = mk((nx > ny ? nx : ny) + 1, s);
    int carry = 0;
    for (int i = 0; i < r.n; i++) {
        int kx = i - (s - x.scale), ky = i - (s - y.scale);
        int u = kx >= 0 && kx < x.n ? x.d[kx] : 0, v = ky >= 0 && ky < y.n ? y.d[ky] : 0;
        int t = sub ? u - v - carry : u + v + carry;
        carry = sub ? t < 0 : t >= 10;
        r.d[i] = (unsigned char)(sub ? (t + 10) % 10 : t % 10);
    }
    r.neg = swap ? bneg : a.neg;
    return norm(r);
}
static Num mulfull(Num a, Num b) {
    if ((long long)a.n * b.n > 400000000LL) rt("number too large");
    Num r = mk(a.n + b.n + 1, a.scale + b.scale);
    unsigned *acc = calloc((size_t)r.n, sizeof *acc);
    for (int i = 0; i < a.n; i++) {
        if (!a.d[i]) continue;
        for (int j = 0; j < b.n; j++) acc[i + j] += (unsigned)(a.d[i] * b.d[j]);
        if (i % 1000000 == 999999) for (int k = 0; k + 1 < r.n; k++) acc[k + 1] += acc[k] / 10, acc[k] %= 10;
    }
    unsigned carry = 0;
    for (int k = 0; k < r.n; k++) { unsigned t = acc[k] + carry; r.d[k] = (unsigned char)(t % 10); carry = t / 10; }
    free(acc);
    r.neg = a.neg ^ b.neg;
    return norm(r);
}
static long long scale_var, ibase = 10, obase = 10;
static Num mul(Num a, Num b) {
    Num r = mulfull(a, b);
    int s = (int)scale_var;
    if (a.scale > s) s = a.scale;
    if (b.scale > s) s = b.scale;
    if (a.scale + b.scale < s) s = a.scale + b.scale;
    Num t = rescale(r, s);
    drop(r);
    return t;
}
/* quotient truncated to `scale` digits */
static Num divide(Num a, Num b, int scale) {
    if (iszero(b)) rt("divide by zero");
    /* integer long division of A*10^shift by B */
    int shift = scale + b.scale - a.scale;
    int nn = a.n + (shift > 0 ? shift : 0), skip = shift < 0 ? -shift : 0;
    int m = b.n;
    while (m > 1 && !b.d[m - 1]) m--;
    Num q = mk(nn + 1, scale);
    unsigned char *rem = calloc((size_t)m + 2, 1);
    for (int i = nn - 1; i >= skip; i--) {
        int k = i - (shift > 0 ? shift : 0);
        int digit = k >= 0 && k < a.n ? a.d[k] : 0;
        memmove(rem + 1, rem, (size_t)m + 1); rem[0] = (unsigned char)digit;
        int count = 0;
        for (;;) {
            int j = m;
            if (!rem[m]) for (j = m - 1; j >= 0 && rem[j] == b.d[j]; j--) {}
            if (!rem[m] && j >= 0 && rem[j] < b.d[j]) break;
            int borrow = 0;
            for (int t = 0; t <= m; t++) {
                int v = rem[t] - (t < m ? b.d[t] : 0) - borrow;
                borrow = v < 0;
                rem[t] = (unsigned char)((v + 10) % 10);
            }
            count++;
        }
        q.d[i - skip] = (unsigned char)count;
    }
    free(rem);
    q.neg = a.neg ^ b.neg;
    return norm(q);
}
static Num modulo(Num a, Num b) {
    Num q = divide(a, b, (int)scale_var), p = mulfull(q, b), r = addsub(a, p, 1);
    int s = (int)scale_var + b.scale;
    if (a.scale > s) s = a.scale;
    Num t = rescale(r, s);
    drop(q); drop(p); drop(r);
    return t;
}
static Num power(Num a, Num b) {
    if (b.scale) { for (int i = 0; i < b.scale; i++) if (b.d[i]) { fprintf(stderr, "bc: non-zero scale in exponent\n"); break; } }
    long long e = toint(b);
    int neg = e < 0;
    unsigned long long k = (unsigned long long)(neg ? -e : e);
    if ((double)a.n * (double)k > 200000) rt("number too large");
    Num r = fromint(1), base = copy(a);
    for (unsigned long long i = k; i; i >>= 1) {
        if (i & 1) { Num t = mulfull(r, base); drop(r); r = t; }
        if (i > 1) { Num t = mulfull(base, base); drop(base); base = t; }
    }
    drop(base);
    if (neg) { Num one = fromint(1), q = divide(one, r, (int)scale_var); drop(one); drop(r); return q; }
    long long s = (long long)a.scale * (long long)k;
    long long lim = scale_var > a.scale ? scale_var : a.scale;
    if (s > lim) s = lim;
    Num t = rescale(r, (int)s);
    drop(r);
    return t;
}
static Num root(Num a) {
    if (a.neg) rt("square root of a negative number");
    int s = (int)scale_var > a.scale ? (int)scale_var : a.scale;
    if (iszero(a)) return rescale(a, 0);
    /* Newton from a power of ten above the root */
    int high = a.n - a.scale;
    Num x = mk(high / 2 + s + 3, s);
    x.d[s + (high > 0 ? (high + 1) / 2 : 0)] = 1;
    x = norm(x);
    Num two = fromint(2);
    for (;;) {
        Num q = divide(a, x, s), sum = addsub(x, q, 0), next = divide(sum, two, s);
        drop(q); drop(sum);
        if (cmp(next, x) >= 0) { drop(next); break; }
        drop(x); x = next;
    }
    drop(two);
    return x;
}

/* ---- conversion ---- */
static int digitv(int c) { return c <= '9' ? c - '0' : c - 'A' + 10; }
static Num parse(const char *s) {
    int len = (int)strlen(s);
    const char *dot = strchr(s, '.');
    int intlen = dot ? (int)(dot - s) : len, frac = dot ? len - intlen - 1 : 0;
    int single = len == 1;
    Num base = fromint(ibase), v = fromint(0);
    for (int i = 0; i < intlen; i++) {
        int d = digitv(s[i]);
        if (!single && d >= ibase) d = (int)ibase - 1;
        Num dn = fromint(d), t = mulfull(v, base), u = addsub(t, dn, 0);
        drop(dn); drop(t); drop(v); v = u;
    }
    if (frac) {
        Num f = fromint(0), div = fromint(1);
        for (int i = intlen + 1; i < len; i++) {
            int d = digitv(s[i]);
            if (d >= ibase) d = (int)ibase - 1;
            Num dn = fromint(d), t = mulfull(f, base), u = addsub(t, dn, 0), w = mulfull(div, base);
            drop(dn); drop(t); drop(f); f = u; drop(div); div = w;
        }
        Num q = divide(f, div, frac), u = addsub(v, q, 0);
        drop(f); drop(div); drop(q); drop(v); v = u;
    }
    drop(base);
    return v;
}
static int column;
static void out(char c) {
    if (column == 68) { fputs("\\\n", stdout); column = 0; }
    putchar(c); column++;
}
static void outs(const char *s) { while (*s) out(*s++); }
static void print_number(Num a) {
    if (iszero(a)) { out('0'); return; }
    if (a.neg) out('-');
    if (obase == 10) {
        int i = a.n - 1;
        while (i >= a.scale && !a.d[i]) i--;
        for (; i >= a.scale; i--) out((char)('0' + a.d[i]));
        if (a.scale) { out('.'); for (i = a.scale - 1; i >= 0; i--) out((char)('0' + (i < a.n ? a.d[i] : 0))); }
        return;
    }
    Num ip = rescale(a, 0), base = fromint(obase);
    ip.neg = 0;
    Num mag = copy(a); mag.neg = 0;
    Num fp = addsub(mag, ip, 1);
    int width = 1; for (long long t = obase - 1; t >= 10; t /= 10) width++;
    long long *digits = NULL; int nd = 0, cap = 0;
    while (!iszero(ip)) {
        Num q = divide(ip, base, 0), p = mulfull(q, base), r = addsub(ip, p, 1);
        if (nd == cap) digits = xrealloc(digits, (size_t)(cap = cap * 2 + 32) * sizeof *digits);
        digits[nd++] = toint(r);
        drop(p); drop(r); drop(ip); ip = q;
    }
    char buf[32];
#define EMIT(v) do { if (obase <= 16) out("0123456789ABCDEF"[v]); else { snprintf(buf, sizeof buf, " %0*lld", width, (long long)(v)); outs(buf); } } while (0)
    while (nd) { long long v = digits[--nd]; EMIT(v); }
    if (a.scale) {
        out('.');
        Num limit = fromint(1);                   /* stop when base^k has more than scale digits */
        while (limit.n <= a.scale) {
            Num t = mulfull(fp, base), d = rescale(t, 0), r = addsub(t, d, 1);
            long long v = toint(d);
            EMIT(v);
            drop(fp); fp = r; drop(t); drop(d);
            Num l = mulfull(limit, base); drop(limit); limit = l;
        }
        drop(limit);
    }
    free(digits); drop(ip); drop(fp); drop(mag); drop(base);
}

/* ---- program ---- */
enum { E_NUM, E_STR, E_VAR, E_ELEM, E_SCALE, E_IBASE, E_OBASE, E_ASSIGN, E_BIN, E_NEG, E_PRE, E_POST, E_CALL, E_LENGTH, E_SQRT, E_SCALEF, E_REL, E_ARRAYARG,
       S_EXPR, S_STR, S_IF, S_WHILE, S_FOR, S_BREAK, S_RETURN, S_QUIT, S_BLOCK };
typedef struct Node { int type, op, name; char *text; struct Node *a, *b, *c, *d, *next; } Node;
typedef struct { Num *v; int n; } Arr;
typedef struct { int nparams, nautos; int params[64], autos[64], parr[64], aarr[64]; Node *body; int defined; } Fn;
static Num vars[26];
static Arr arrays[26];
static Fn fns[26];
static Num last;

/* ---- lexer over the concatenated input ---- */
static FILE **inputs; static int ninputs, curinput;
static int la = -2, la2 = -2;
static int rawc(void) {
    while (curinput < ninputs) {
        int c = getc(inputs[curinput]);
        if (c != EOF) return c;
        curinput++;
    }
    return EOF;
}
static int peekc(void) { if (la == -2) la = la2 != -2 ? la2 : rawc(), la2 = -2; return la; }
static int getch(void) { int c = peekc(); la = -2; return c; }
static int peek2(void) { peekc(); if (la2 == -2) la2 = rawc(); return la2; }

enum { T_EOF = 256, T_NUM, T_STR, T_NAME, T_KW, T_OP, T_NL };
static int tk; static char *tktext; static size_t tkcap; static int tkop; static int peeked;
static void push(size_t *n, int c) {
    if (*n + 2 > tkcap) tktext = xrealloc(tktext, tkcap = tkcap * 2 + 64);
    tktext[(*n)++] = (char)c; tktext[*n] = 0;
}
static const char *const kws[] = {"auto", "break", "define", "for", "ibase", "if", "length", "obase", "quit", "return", "scale", "sqrt", "while", NULL};
enum { K_AUTO, K_BREAK, K_DEFINE, K_FOR, K_IBASE, K_IF, K_LENGTH, K_OBASE, K_QUIT, K_RETURN, K_SCALE, K_SQRT, K_WHILE };
static void lex(void) {
    int c;
    for (;;) {
        c = getch();
        if (c == ' ' || c == '\t' || c == '\r') continue;
        if (c == '\\' && peekc() == '\n') { getch(); continue; }
        if (c == '/' && peekc() == '*') {
            getch();
            int prev = 0;
            while ((c = getch()) != EOF && !(prev == '*' && c == '/')) prev = c;
            continue;
        }
        break;
    }
    size_t n = 0;
    push(&n, 0); n = 0; tktext[0] = 0;
    if (c == EOF) { tk = T_EOF; return; }
    if (c == '\n') { tk = T_NL; return; }
    if (isdigit(c) || (c >= 'A' && c <= 'F') || c == '.') {
        push(&n, c);
        for (;;) {
            int d = peekc();
            if (d == '\\' && peek2() == '\n') { getch(); getch(); continue; }
            if (!(d != EOF && (isdigit(d) || (d >= 'A' && d <= 'F') || d == '.'))) break;
            push(&n, getch());
        }
        tk = T_NUM; return;
    }
    if (islower(c)) {
        push(&n, c);
        while (peekc() != EOF && (islower(peekc()) || peekc() == '_')) push(&n, getch());
        for (int i = 0; kws[i]; i++) if (!strcmp(kws[i], tktext)) { tk = T_KW; tkop = i; return; }
        tk = T_NAME; tkop = tktext[0] - 'a'; return;
    }
    if (c == '"') { while ((c = getch()) != EOF && c != '"') push(&n, c); tk = T_STR; return; }
    push(&n, c);
    int d = peekc();
    if (d == '=' && strchr("=<>!+-*/%^", c)) push(&n, getch());
    else if ((c == '+' && d == '+') || (c == '-' && d == '-')) push(&n, getch());
    tk = T_OP;
}
static void peek(void) { if (!peeked) lex(), peeked = 1; }
static void advance(void) { peek(); peeked = 0; }
static int isop(const char *o) { peek(); return tk == T_OP && !strcmp(tktext, o); }
static int acc(const char *o) { if (!isop(o)) return 0; advance(); return 1; }
static int iskw(int k) { peek(); return tk == T_KW && tkop == k; }
static jmp_buf syn;
static void syntax(void) { fflush(stdout); fprintf(stderr, "bc: syntax error\n"); longjmp(syn, 1); }
static void need(const char *o) { if (!acc(o)) syntax(); }
static Node *node(int type, Node *a, Node *b) { Node *n = calloc(1, sizeof *n); n->type = type; n->a = a; n->b = b; return n; }

static Node *expr(int min);
static int isassignop(void) { peek(); return tk == T_OP && (!strcmp(tktext, "=") || (strlen(tktext) == 2 && tktext[1] == '=' && strchr("+-*/%^", tktext[0]))); }
static int lvalue(Node *n) { return n->type == E_VAR || n->type == E_ELEM || n->type == E_SCALE || n->type == E_IBASE || n->type == E_OBASE; }
static Node *named(void) {
    peek();
    if (tk == T_KW && (tkop == K_IBASE || tkop == K_OBASE || tkop == K_SCALE)) {
        int k = tkop; advance();
        if (k == K_SCALE && acc("(")) { Node *n = node(E_SCALEF, expr(0), 0); need(")"); return n; }
        return node(k == K_IBASE ? E_IBASE : k == K_OBASE ? E_OBASE : E_SCALE, 0, 0);
    }
    if (tk != T_NAME) syntax();
    if (tktext[1]) syntax();
    int name = tkop; advance();
    if (acc("[")) {
        Node *n = node(E_ELEM, NULL, 0); n->name = name;
        if (!acc("]")) { n->a = expr(0); need("]"); } else n->type = E_ARRAYARG;
        return n;
    }
    if (acc("(")) {
        Node *n = node(E_CALL, 0, 0); n->name = name;
        Node **tail = &n->a;
        if (!acc(")")) {
            do { *tail = expr(0); tail = &(*tail)->next; } while (acc(","));
            need(")");
        }
        return n;
    }
    Node *n = node(E_VAR, 0, 0); n->name = name;
    return n;
}
static Node *primary(void) {
    peek();
    if (tk == T_NUM) { Node *n = node(E_NUM, 0, 0); n->text = xstrdup(tktext); advance(); return n; }
    if (acc("(")) { Node *n = expr(0); need(")"); n->op |= 256; return n; }
    if (acc("++") || (isop("--") && acc("--"))) { int op = tktext[0]; Node *v = named(); if (!lvalue(v)) syntax(); Node *n = node(E_PRE, v, 0); n->op = op; return n; }
    if (iskw(K_LENGTH) || iskw(K_SQRT)) { int t = tkop == K_LENGTH ? E_LENGTH : E_SQRT; advance(); need("("); Node *n = node(t, expr(0), 0); need(")"); return n; }
    Node *v = named();
    if (lvalue(v) && (isop("++") || isop("--"))) { int op = tktext[0]; advance(); Node *n = node(E_POST, v, 0); n->op = op; return n; }
    return v;
}
/* precedence: relational < assignment < + - < * / % < ^ < unary - < ++ -- */
enum { P_REL = 1, P_ASSIGN, P_ADD, P_MUL, P_POW, P_UNARY };
static Node *expr(int min) {
    Node *l;
    if (acc("-")) l = node(E_NEG, expr(P_UNARY), 0);
    else l = primary();
    for (;;) {
        peek();
        if (tk != T_OP) return l;
        if (isassignop() && lvalue(l) && !(l->op & 256) && min <= P_UNARY) {
            char op = tktext[0]; advance();
            Node *n = node(E_ASSIGN, l, expr(P_ASSIGN)); n->op = op; l = n; continue;
        }
        int p, rassoc = 0;
        if (!strcmp(tktext, "==") || !strcmp(tktext, "<=") || !strcmp(tktext, ">=") || !strcmp(tktext, "!=") || !strcmp(tktext, "<") || !strcmp(tktext, ">")) p = P_REL;
        else if (!strcmp(tktext, "+") || !strcmp(tktext, "-")) p = P_ADD;
        else if (!strcmp(tktext, "*") || !strcmp(tktext, "/") || !strcmp(tktext, "%")) p = P_MUL;
        else if (!strcmp(tktext, "^")) p = P_POW, rassoc = 1;
        else return l;
        if (p < min) return l;
        Node *n = node(p == P_REL ? E_REL : E_BIN, l, 0);
        n->op = tktext[0]; if (p == P_REL) n->name = tktext[1] == '=';
        advance();
        n->b = expr(rassoc ? p : p + 1);
        l = n;
    }
}
static Node *statement(void);
static void skipnl(void) { peek(); while (tk == T_NL) advance(), peek(); }
static Node *body_until_brace(void) {
    Node *b = node(S_BLOCK, 0, 0), **tail = &b->a;
    for (;;) {
        peek();
        while (tk == T_NL || isop(";")) advance(), peek();
        if (acc("}")) return b;
        if (tk == T_EOF) syntax();
        *tail = statement(); tail = &(*tail)->next;
    }
}
static Node *statement(void) {
    peek();
    if (tk == T_STR) { Node *n = node(S_STR, 0, 0); n->text = xstrdup(tktext); advance(); return n; }
    if (acc("{")) return body_until_brace();
    if (tk == T_KW) {
        if (tkop == K_IF) { advance(); need("("); Node *n = node(S_IF, expr(0), 0); need(")"); n->b = statement(); return n; }
        if (tkop == K_WHILE) { advance(); need("("); Node *n = node(S_WHILE, expr(0), 0); need(")"); n->b = statement(); return n; }
        if (tkop == K_FOR) {
            advance(); need("(");
            Node *n = node(S_FOR, 0, 0);
            n->a = expr(0); need(";"); n->b = expr(0); need(";"); n->c = expr(0); need(")");
            n->d = statement();
            return n;
        }
        if (tkop == K_BREAK) { advance(); return node(S_BREAK, 0, 0); }
        if (tkop == K_QUIT) exit(0);                  /* quit takes effect as soon as it is read */
        if (tkop == K_RETURN) {
            advance();
            Node *n = node(S_RETURN, 0, 0);
            peek();
            if (!(tk == T_NL || isop(";") || isop("}"))) { need("("); if (!acc(")")) { n->a = expr(0); need(")"); } }
            return n;
        }
    }
    return node(S_EXPR, expr(0), 0);
}
static void define(void) {
    advance();
    peek();
    if (tk != T_NAME || tktext[1]) syntax();
    Fn *f = &fns[tkop];
    memset(f, 0, sizeof *f);
    advance(); need("(");
    while (!acc(")")) {
        peek(); if (tk != T_NAME || f->nparams == 64) syntax();
        int name = tkop; advance();
        if (acc("[")) need("]"), f->parr[f->nparams] = 1;
        f->params[f->nparams++] = name;
        if (!acc(",")) { need(")"); break; }
    }
    skipnl(); need("{"); skipnl();
    if (iskw(K_AUTO)) {
        advance();
        do {
            peek(); if (tk != T_NAME || f->nautos == 64) syntax();
            int name = tkop; advance();
            if (acc("[")) need("]"), f->aarr[f->nautos] = 1;
            f->autos[f->nautos++] = name;
        } while (acc(","));
    }
    f->body = body_until_brace();
    f->defined = 1;
}

/* ---- evaluation ---- */
enum { C_OK, C_BREAK, C_RETURN };
static Num retval;
static int depth;
static Num eval(Node *n);
static int exec(Node *n);
static Num *element(int name, Node *index) {
    Num i = eval(index);
    long long k = toint(i);
    drop(i);
    if (k < 0 || k >= 65536) rt("array index out of range");
    Arr *a = &arrays[name];
    if (k >= a->n) {
        a->v = xrealloc(a->v, (size_t)(k + 1) * sizeof *a->v);
        for (int j = a->n; j <= k; j++) a->v[j] = fromint(0);
        a->n = (int)k + 1;
    }
    return &a->v[k];
}
static Num getv(Node *n, Num *slot) {
    switch (n->type) {
    case E_VAR: return copy(vars[n->name]);
    case E_ELEM: return copy(*slot);
    case E_SCALE: return fromint(scale_var);
    case E_IBASE: return fromint(ibase);
    default: return fromint(obase);
    }
}
static void setv(Node *n, Num *slot, Num v) {
    if (n->type == E_VAR) { drop(vars[n->name]); vars[n->name] = copy(v); }
    else if (n->type == E_ELEM) { drop(*slot); *slot = copy(v); }
    else {
        long long x = toint(v);
        if (n->type == E_SCALE) scale_var = x < 0 ? 0 : x > 100000 ? 100000 : x;
        else if (n->type == E_IBASE) ibase = x < 2 ? 2 : x > 16 ? 16 : x;
        else obase = x < 2 ? 2 : x > 1000000 ? 1000000 : x;
    }
}
static Num binop(int op, Num a, Num b) {
    switch (op) {
    case '+': return addsub(a, b, 0);
    case '-': return addsub(a, b, 1);
    case '*': return mul(a, b);
    case '/': return divide(a, b, (int)scale_var);
    case '%': return modulo(a, b);
    default: return power(a, b);
    }
}
static Num call(Node *n) {
    Fn *f = &fns[n->name];
    if (!f->defined) rt("undefined function");
    Num vals[64]; Arr avals[64];
    int k = 0;
    for (Node *a = n->a; a; a = a->next, k++) {
        if (k >= f->nparams) rt("parameter number mismatch");
        if (f->parr[k]) {
            if (a->type != E_ARRAYARG) rt("parameter type mismatch");
            Arr *src = &arrays[a->name];
            avals[k].n = src->n; avals[k].v = xrealloc(NULL, (size_t)(src->n + 1) * sizeof(Num));
            for (int j = 0; j < src->n; j++) avals[k].v[j] = copy(src->v[j]);
        } else vals[k] = eval(a);
    }
    if (k != f->nparams) rt("parameter number mismatch");
    if (++depth > 5000) rt("recursion too deep");
    /* dynamic scoping: save the outer variables, install the new ones */
    Num saved[128]; Arr asaved[128];
    for (int i = 0; i < f->nparams + f->nautos; i++) {
        int isp = i < f->nparams, name = isp ? f->params[i] : f->autos[i - f->nparams];
        if (isp ? f->parr[i] : f->aarr[i - f->nparams]) { asaved[i] = arrays[name]; arrays[name] = isp ? avals[i] : (Arr){NULL, 0}; }
        else { saved[i] = vars[name]; vars[name] = isp ? vals[i] : fromint(0); }
    }
    drop(retval); retval = fromint(0);
    exec(f->body);
    Num r = copy(retval);
    for (int i = f->nparams + f->nautos - 1; i >= 0; i--) {
        int isp = i < f->nparams, name = isp ? f->params[i] : f->autos[i - f->nparams];
        if (isp ? f->parr[i] : f->aarr[i - f->nparams]) {
            for (int j = 0; j < arrays[name].n; j++) drop(arrays[name].v[j]);
            free(arrays[name].v); arrays[name] = asaved[i];
        } else { drop(vars[name]); vars[name] = saved[i]; }
    }
    depth--;
    return r;
}
static Num eval(Node *n) {
    switch (n->type) {
    case E_NUM: return parse(n->text);
    case E_VAR: case E_SCALE: case E_IBASE: case E_OBASE: return getv(n, NULL);
    case E_ELEM: return copy(*element(n->name, n->a));
    case E_ASSIGN: {
        Num v = eval(n->b), *slot = n->a->type == E_ELEM ? element(n->a->name, n->a->a) : NULL;
        if ((n->op & 255) != '=') { Num old = getv(n->a, slot), r = binop(n->op & 255, old, v); drop(old); drop(v); v = r; }
        setv(n->a, slot, v);
        return v;
    }
    case E_BIN: { Num a = eval(n->a), b = eval(n->b), r = binop(n->op & 255, a, b); drop(a); drop(b); return r; }
    case E_REL: {
        Num a = eval(n->a), b = eval(n->b);
        int c = cmp(a, b), op = n->op & 255, eq = n->name;
        int r = op == '=' ? !c : op == '!' ? c != 0 : op == '<' ? c < 0 || (eq && !c) : c > 0 || (eq && !c);
        drop(a); drop(b);
        return fromint(r);
    }
    case E_NEG: { Num a = eval(n->a); if (!iszero(a)) a.neg = !a.neg; return a; }
    case E_PRE: case E_POST: {
        Num *slot = n->a->type == E_ELEM ? element(n->a->name, n->a->a) : NULL;
        Num old = getv(n->a, slot), one = fromint(1), v = addsub(old, one, (n->op & 255) == '-');
        drop(one);
        setv(n->a, slot, v);
        if (n->type == E_PRE) { drop(old); return v; }
        drop(v);
        return old;
    }
    case E_CALL: return call(n);
    case E_LENGTH: {
        Num a = eval(n->a);
        int i = a.n - 1;
        while (i >= 0 && !a.d[i]) i--;
        int len = iszero(a) ? (a.scale ? a.scale : 1) : (i + 1 > a.scale ? i + 1 : a.scale);
        drop(a);
        return fromint(len);
    }
    case E_SCALEF: { Num a = eval(n->a); int s = a.scale; drop(a); return fromint(s); }
    case E_SQRT: { Num a = eval(n->a), r = root(a); drop(a); return r; }
    }
    rt("bad expression");
    return fromint(0);
}
static int truth(Node *n) { Num v = eval(n); int r = !iszero(v); drop(v); return r; }
static int exec(Node *n) {
    int c;
    switch (n->type) {
    case S_EXPR: {
        Num v = eval(n->a);
        if (!(n->a->type == E_ASSIGN && !(n->a->op & 256))) {
            column = 0; print_number(v); putchar('\n'); fflush(stdout);
            drop(last); last = copy(v);
        }
        drop(v);
        return C_OK;
    }
    case S_STR: fputs(n->text, stdout); fflush(stdout); return C_OK;
    case S_BLOCK: for (Node *s = n->a; s; s = s->next) if ((c = exec(s))) return c; return C_OK;
    case S_IF: return truth(n->a) ? exec(n->b) : C_OK;
    case S_WHILE: while (truth(n->a)) { c = exec(n->b); if (c == C_BREAK) break; if (c) return c; } return C_OK;
    case S_FOR: {
        Num v = eval(n->a); drop(v);
        while (truth(n->b)) { c = exec(n->d); if (c == C_BREAK) break; if (c) return c; v = eval(n->c); drop(v); }
        return C_OK;
    }
    case S_BREAK: return C_BREAK;
    case S_RETURN: { Num v = n->a ? eval(n->a) : fromint(0); drop(retval); retval = v; return C_RETURN; }
    }
    return C_OK;
}

/* -l library, written in bc itself */
static const char *const mathlib =
"scale=20\n"
"define e(x){auto b,s,v,t,i,n,f\n b=ibase;ibase=A\n s=scale;n=0\n if(x<0){f=1;x=-x}\n scale=s+length(x)+6\n while(x>1){x/=2;n+=1;scale+=1}\n"
" v=1+x;t=x\n for(i=2;i<100000;i+=1){t*=x;t/=i;if(t==0)break;v+=t}\n while(n>0){v*=v;n-=1}\n scale=s\n ibase=b\n if(f)return(1/v)\n return(v/1)}\n"
"define l(x){auto b,s,y,z,t,v,i,f\n b=ibase;ibase=A\n if(x<=0){ibase=b;return((1-10^scale)/1)}\n s=scale;scale=s+10;f=2\n"
" while(x>=2){x=sqrt(x);f*=2}\n while(x<=.5){x=sqrt(x);f*=2}\n y=(x-1)/(x+1);z=y*y;t=y;v=y\n for(i=3;i<100000;i+=2){t*=z;if(t/i==0)break;v+=t/i}\n v*=f\n scale=s\n ibase=b\n return(v/1)}\n"
"define s(x){auto b,s,t,v,z,i,q\n b=ibase;ibase=A\n s=scale;scale=s+length(x)+10\n z=4*a(1)\n scale=0\n q=(x/z+.5*(1-2*(x<0)))/1\n x-=q*z\n"
" if(q%2!=0)x=-x\n scale=s+length(x)+10\n t=x;v=x;z=-x*x\n for(i=3;i<100000;i+=2){t*=z/(i*(i-1));if(t==0)break;v+=t}\n scale=s\n ibase=b\n return(v/1)}\n"
"define c(x){auto b,s,v\n b=ibase;ibase=A\n s=scale;scale=s+length(x)+10\n v=s(x+2*a(1))\n scale=s\n ibase=b\n return(v/1)}\n"
"define a(x){auto b,s,t,v,z,i,f,n\n b=ibase;ibase=A\n s=scale;scale=s+10;f=1\n if(x<0){f=-1;x=-x}\n n=1\n while(x>.2){x=x/(1+sqrt(1+x*x));n*=2}\n"
" t=x;v=x;z=-x*x\n for(i=3;i<100000;i+=2){t*=z;if(t/i==0)break;v+=t/i}\n v*=n*f\n scale=s\n ibase=b\n return(v/1)}\n"
"define j(n,x){auto b,s,t,v,z,i,f,k\n b=ibase;ibase=A\n s=scale;scale=0;n=n/1\n f=1\n if(n<0){n=-n;if(n%2==1)f=-1}\n scale=s+length(x)*2+x+10\n"
" t=1\n for(i=2;i<=n;i+=1)t*=i\n t=(x/2)^n/t;v=t;z=-x*x/4\n for(k=1;k<100000;k+=1){t*=z/(k*(n+k));if(t==0)break;v+=t}\n scale=s\n ibase=b\n return(f*v/1)}\n";

int main(int argc, char **argv) {
    prog = "bc";
    int i = 1, lib = 0;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (!strcmp(argv[i], "-l")) lib = 1; else if (!strcmp(argv[i], "--")) { i++; break; } else die(1, "usage: bc [-l] [file...]");
    }
    inputs = xrealloc(NULL, (size_t)(argc + 2) * sizeof *inputs);
    if (lib) inputs[ninputs++] = fmemopen((void *)mathlib, strlen(mathlib), "r");
    for (; i < argc; i++) { FILE *f = fopen(argv[i], "r"); if (!f) die(1, "%s: %s", argv[i], strerror(errno)); inputs[ninputs++] = f; }
    inputs[ninputs++] = stdin;
    for (int k = 0; k < 26; k++) vars[k] = fromint(0);
    last = fromint(0); retval = fromint(0);
    if (setjmp(syn)) { peek(); while (tk != T_NL && tk != T_EOF) advance(), peek(); }
    if (setjmp(recover)) depth = 0;
    for (;;) {
        peek();
        if (tk == T_EOF) break;
        if (tk == T_NL || isop(";")) { advance(); continue; }
        if (iskw(K_DEFINE)) { define(); continue; }
        Node *s = statement();
        peek();
        if (!(tk == T_NL || tk == T_EOF || isop(";"))) syntax();
        exec(s);
    }
    return 0;
}
