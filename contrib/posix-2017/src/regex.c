/* POSIX BRE and ERE. The pattern is compiled to a node tree and matched by backtracking.
 * Every match length is explored, so the overall match is leftmost-longest; subexpression
 * choice follows greedy order, which can differ from the POSIX subexpression rule in corner
 * cases. Worst case time is exponential. */
#include <ctype.h>
#include <regex.h>
#include <stdlib.h>
#include <string.h>

enum { N_CHAR, N_ANY, N_SET, N_BOL, N_EOL, N_GROUP, N_REF, N_REPEAT, N_END_GROUP };
typedef struct Node Node;
struct Node {
    int type, ch, idx, min, max;
    unsigned char set[32];
    Node *next;                 /* following atom in the same branch */
    Node *sub;                  /* repeated atom */
    Node **alt; int nalt;       /* group branches */
};
typedef struct { Node **all; size_t n, cap; Node *root; int flags, ngroups; } Prog;

typedef struct { const char *p; int ext, flags, ngroups, err, depth; unsigned closed; Prog *prog; } Parser;

static Node *node(Parser *ps, int type) {
    Prog *g = ps->prog;
    Node *n = calloc(1, sizeof *n);
    if (n && g->n == g->cap) {
        Node **v = realloc(g->all, (g->cap * 2 + 16) * sizeof *v);
        if (!v) { free(n); n = NULL; } else g->all = v, g->cap = g->cap * 2 + 16;
    }
    if (!n) { ps->err = REG_ESPACE; return NULL; }
    n->type = type; g->all[g->n++] = n;
    return n;
}
static void setbit(unsigned char *s, int c) { s[c / 8] |= 1 << c % 8; }

static Node *parse_alt(Parser *ps);

static Node *parse_set(Parser *ps) {
    Node *n = node(ps, N_SET);
    if (!n) return NULL;
    const char *p = ps->p;
    int neg = 0;
    if (*p == '^') neg = 1, p++;
    for (int first = 1;; first = 0) {
        if (!*p) { ps->err = REG_EBRACK; return NULL; }
        if (*p == ']' && !first) break;
        if (*p == '[' && p[1] == ':') {
            static const char *const names[] = {"alnum","alpha","blank","cntrl","digit","graph","lower","print","punct","space","upper","xdigit"};
            static int (*const fns[])(int) = {isalnum,isalpha,isblank,iscntrl,isdigit,isgraph,islower,isprint,ispunct,isspace,isupper,isxdigit};
            const char *e = strstr(p + 2, ":]");
            int k = -1;
            for (int i = 0; e && i < 12; i++) if (strlen(names[i]) == (size_t)(e - p - 2) && !strncmp(names[i], p + 2, (size_t)(e - p - 2))) k = i;
            if (k < 0) { ps->err = REG_ECTYPE; return NULL; }
            for (int c = 1; c < 128; c++) if (fns[k](c)) setbit(n->set, c);
            p = e + 2;
            continue;
        }
        int lo;
        if (*p == '[' && (p[1] == '.' || p[1] == '=')) {
            if (!p[2] || p[3] != p[1] || p[4] != ']') { ps->err = REG_ECOLLATE; return NULL; }
            lo = (unsigned char)p[2]; p += 5;
        } else lo = (unsigned char)*p++;
        int hi = lo;
        if (*p == '-' && p[1] && p[1] != ']') {
            hi = (unsigned char)p[1]; p += 2;
            if (hi < lo) { ps->err = REG_ERANGE; return NULL; }
        }
        for (int c = lo; c <= hi; c++) setbit(n->set, c);
    }
    ps->p = p + 1;
    if (ps->flags & REG_ICASE)
        for (int c = 0; c < 128; c++)
            if (n->set[c / 8] >> c % 8 & 1) setbit(n->set, tolower(c)), setbit(n->set, toupper(c));
    if (neg) {
        for (int i = 0; i < 32; i++) n->set[i] = (unsigned char)~n->set[i];
        if (ps->flags & REG_NEWLINE) n->set['\n' / 8] &= (unsigned char)~(1 << '\n' % 8);
    }
    return n;
}

static int at_branch_end(Parser *ps) {
    const char *p = ps->p;
    if (!*p) return 1;
    if (ps->ext) return *p == '|' || (*p == ')' && ps->depth);
    return p[0] == '\\' && p[1] == ')';
}

static Node *parse_atom(Parser *ps, int first) {
    char c = *ps->p++;
    int group = 0;
    if (ps->ext) {
        if (c == '(') group = 1;
        else if (c == '^') return node(ps, N_BOL);
        else if (c == '$') return node(ps, N_EOL);
        else if (c == '*' || c == '+' || c == '?' || c == '{') { ps->err = REG_BADRPT; return NULL; }
    } else {
        if (c == '^' && first) return node(ps, N_BOL);
        if (c == '$' && (!*ps->p || (ps->p[0] == '\\' && ps->p[1] == ')'))) return node(ps, N_EOL);
        if (c == '\\' && *ps->p == '(') ps->p++, group = 1;
    }
    if (group) {
        int idx = ++ps->ngroups;
        ps->depth++;
        Node *n = parse_alt(ps);
        ps->depth--;
        if (!n) return NULL;
        n->idx = idx;
        if (ps->ext) { if (*ps->p != ')') { ps->err = REG_EPAREN; return NULL; } ps->p++; }
        else { if (ps->p[0] != '\\' || ps->p[1] != ')') { ps->err = REG_EPAREN; return NULL; } ps->p += 2; }
        if (idx < 32) ps->closed |= 1u << idx;
        return n;
    }
    if (c == '.') return node(ps, N_ANY);
    if (c == '[') return parse_set(ps);
    if (c == '\\') {
        c = *ps->p++;
        if (!c) { ps->err = REG_EESCAPE; return NULL; }
        if (!ps->ext) {
            if (c >= '1' && c <= '9') {
                if (!(ps->closed >> (c - '0') & 1)) { ps->err = REG_ESUBREG; return NULL; }
                Node *n = node(ps, N_REF);
                if (n) n->idx = c - '0';
                return n;
            }
            if (c == ')') { ps->err = REG_EPAREN; return NULL; }
            if (c == '{') { ps->err = REG_BADRPT; return NULL; }
        }
    }
    Node *n = node(ps, N_CHAR);
    if (n) n->ch = (unsigned char)c;
    return n;
}

static int parse_count(Parser *ps) {
    if (!isdigit((unsigned char)*ps->p)) return -1;
    int v = 0;
    while (isdigit((unsigned char)*ps->p)) { v = v * 10 + *ps->p++ - '0'; if (v > 32767) return -2; }
    return v;
}

static Node *parse_piece(Parser *ps, int first) {
    Node *a = parse_atom(ps, first);
    while (a && !ps->err) {
        int min = 0, max = -1;
        const char *p = ps->p;
        if (a->type == N_BOL && !ps->ext) break;
        if (*p == '*') ps->p++;
        else if (ps->ext && *p == '+') ps->p++, min = 1;
        else if (ps->ext && *p == '?') ps->p++, max = 1;
        else if (ps->ext ? *p == '{' : p[0] == '\\' && p[1] == '{') {
            ps->p += ps->ext ? 1 : 2;
            min = max = parse_count(ps);
            if (min < 0) { ps->err = REG_BADBR; return NULL; }
            if (*ps->p == ',') { ps->p++; max = parse_count(ps); if (max == -2) { ps->err = REG_BADBR; return NULL; } }
            const char *close = ps->ext ? "}" : "\\}";
            if (strncmp(ps->p, close, strlen(close))) { ps->err = REG_EBRACE; return NULL; }
            ps->p += strlen(close);
            if (max >= 0 && max < min) { ps->err = REG_BADBR; return NULL; }
        } else break;
        Node *r = node(ps, N_REPEAT);
        if (r) r->sub = a, r->min = min, r->max = max;
        a = r;
    }
    return a;
}

static Node *parse_alt(Parser *ps) {
    Node *g = node(ps, N_GROUP);
    if (!g) return NULL;
    for (;;) {
        Node *head = NULL, **tail = &head;
        for (int first = 1; !ps->err && !at_branch_end(ps); first = 0) {
            int lit_star = !ps->ext && first && *ps->p == '*';
            Node *n;
            if (lit_star) { ps->p++; n = node(ps, N_CHAR); if (n) n->ch = '*'; }
            else n = parse_piece(ps, first);
            if (!n) break;
            *tail = n; tail = &n->next;
            if (!ps->ext && n->type == N_BOL && *ps->p == '*') { ps->p++; Node *s = node(ps, N_CHAR); if (s) { s->ch = '*'; *tail = s; tail = &s->next; } }
        }
        if (ps->err) return NULL;
        Node **v = realloc(g->alt, (size_t)(g->nalt + 1) * sizeof *v);
        if (!v) { ps->err = REG_ESPACE; return NULL; }
        g->alt = v; g->alt[g->nalt++] = head;
        if (ps->ext && *ps->p == '|') { ps->p++; continue; }
        return g;
    }
}

/* ---- matcher: continuation passing backtracking ---- */
typedef struct {
    const char *s, *end;
    int flags, eflags;
    regmatch_t cur[32], best[32];
    const char *bestend;
    long steps;
} M;
typedef struct Cont Cont;
struct Cont { Node *next; Cont *up; int type, count; Node *node; const char *mark; };

static int run(M *m, Node *n, const char *s, Cont *k, int depth);

/* one repetition step: try another copy (greedy), then stop */
static int repeat(M *m, Node *r, int count, const char *s, Cont *k, int depth) {
    if (r->max < 0 || count < r->max) {
        Cont c = {NULL, k, N_REPEAT, count + 1, r, s};
        Node one = *r->sub;
        one.next = NULL;
        if (run(m, &one, s, &c, depth + 1)) return 1;
    }
    if (count >= r->min) return run(m, r->next, s, k, depth + 1);
    return 0;
}

static int resume(M *m, const char *s, Cont *k, int depth) {
    if (!k) {
        if (!m->bestend || s > m->bestend) { m->bestend = s; memcpy(m->best, m->cur, sizeof m->cur); }
        return s == m->end;        /* cannot do better than end of string */
    }
    if (k->type == N_END_GROUP) {
        Node *g = k->node;
        int i = g->idx;
        regmatch_t old = {0};
        if (i < 32) { old = m->cur[i]; m->cur[i].rm_so = (regoff_t)(k->mark - m->s); m->cur[i].rm_eo = (regoff_t)(s - m->s); }
        int r = run(m, k->next, s, k->up, depth + 1);
        if (!r && i < 32) m->cur[i] = old;
        return r;
    }
    /* repetition finished one copy; an empty copy beyond the minimum ends the loop */
    Node *rep = k->node;
    if (s == k->mark && k->count > rep->min) return 0;
    if (s == k->mark) return run(m, rep->next, s, k->up, depth + 1);
    return repeat(m, rep, k->count, s, k->up, depth + 1);
}

static int same(M *m, unsigned char a, unsigned char b) {
    return a == b || ((m->flags & REG_ICASE) && tolower(a) == tolower(b));
}

static int run(M *m, Node *n, const char *s, Cont *k, int depth) {
    if (depth > 20000 || ++m->steps > 20000000) return 0;
    for (; n; n = n->next) {
        switch (n->type) {
        case N_CHAR:
            if (s >= m->end || !same(m, (unsigned char)*s, (unsigned char)n->ch)) return 0;
            s++; break;
        case N_ANY:
            if (s >= m->end || ((m->flags & REG_NEWLINE) && *s == '\n')) return 0;
            s++; break;
        case N_SET: {
            if (s >= m->end) return 0;
            unsigned char c = (unsigned char)*s;
            if (!(n->set[c / 8] >> c % 8 & 1)) return 0;
            s++; break;
        }
        case N_BOL:
            if (!((s == m->s && !(m->eflags & REG_NOTBOL)) || ((m->flags & REG_NEWLINE) && s > m->s && s[-1] == '\n'))) return 0;
            break;
        case N_EOL:
            if (!((s == m->end && !(m->eflags & REG_NOTEOL)) || ((m->flags & REG_NEWLINE) && s < m->end && *s == '\n'))) return 0;
            break;
        case N_REF: {
            regmatch_t g = m->cur[n->idx];
            if (g.rm_so < 0) return 0;
            for (regoff_t i = g.rm_so; i < g.rm_eo; i++, s++)
                if (s >= m->end || !same(m, (unsigned char)*s, (unsigned char)m->s[i])) return 0;
            break;
        }
        case N_REPEAT:
            return repeat(m, n, 0, s, k, depth + 1);
        case N_GROUP: {
            Cont c = {n->next, k, N_END_GROUP, 0, n, s};
            for (int i = 0; i < n->nalt; i++)
                if (run(m, n->alt[i], s, &c, depth + 1)) return 1;
            return 0;
        }
        }
    }
    return resume(m, s, k, depth + 1);
}

static void destroy(Prog *g) {
    for (size_t i = 0; i < g->n; i++) { free(g->all[i]->alt); free(g->all[i]); }
    free(g->all); free(g);
}

int regcomp(regex_t *restrict re, const char *restrict pat, int flags) {
    Prog *g = calloc(1, sizeof *g);
    if (!g) return REG_ESPACE;
    Parser ps = {.p = pat, .ext = flags & REG_EXTENDED, .flags = flags, .prog = g};
    g->root = parse_alt(&ps);
    if (!ps.err && *ps.p) ps.err = REG_EPAREN;
    if (ps.err || !g->root) { destroy(g); return ps.err ? ps.err : REG_ESPACE; }
    g->flags = flags; g->ngroups = ps.ngroups;
    memset(re, 0, sizeof *re);
    re->re_nsub = (size_t)ps.ngroups;
    re->__buffer = (void *)g;
    return 0;
}

int regexec(const regex_t *restrict re, const char *restrict s, size_t nmatch, regmatch_t *restrict pm, int eflags) {
    const Prog *g = (const void *)re->__buffer;
    M m = {.s = s, .end = s + strlen(s), .flags = g->flags, .eflags = eflags};
    for (const char *p = s; p <= m.end; p++) {
        for (int i = 0; i < 32; i++) m.cur[i].rm_so = m.cur[i].rm_eo = -1;
        m.bestend = NULL; m.steps = 0;
        run(&m, g->root, p, NULL, 0);
        if (m.bestend) {
            if (!(g->flags & REG_NOSUB))
                for (size_t i = 0; i < nmatch; i++) {
                    if (i == 0) pm[0].rm_so = (regoff_t)(p - s), pm[0].rm_eo = (regoff_t)(m.bestend - s);
                    else if (i < 32) pm[i] = m.best[i];
                    else pm[i].rm_so = pm[i].rm_eo = -1;
                }
            return 0;
        }
    }
    return REG_NOMATCH;
}

size_t regerror(int code, const regex_t *restrict re, char *restrict buf, size_t n) {
    static const char *const msg[] = {
        [0] = "Success", [REG_NOMATCH] = "No match", [REG_BADPAT] = "Invalid regular expression",
        [REG_ECOLLATE] = "Invalid collation character", [REG_ECTYPE] = "Invalid character class name",
        [REG_EESCAPE] = "Trailing backslash", [REG_ESUBREG] = "Invalid back reference", [REG_EBRACK] = "Unmatched [",
        [REG_EPAREN] = "Unmatched ( or \\(", [REG_EBRACE] = "Unmatched \\{", [REG_BADBR] = "Invalid content of \\{\\}",
        [REG_ERANGE] = "Invalid range end", [REG_ESPACE] = "Memory exhausted", [REG_BADRPT] = "Invalid preceding regular expression"};
    (void)re;
    const char *m = code >= 0 && code < (int)(sizeof msg / sizeof *msg) && msg[code] ? msg[code] : "Unknown error";
    size_t len = strlen(m) + 1;
    if (n) { size_t c = len < n ? len : n; memcpy(buf, m, c - 1); buf[c - 1] = 0; }
    return len;
}
void regfree(regex_t *re) {
    if (re->__buffer) destroy((void *)re->__buffer);
    re->__buffer = NULL;
}
