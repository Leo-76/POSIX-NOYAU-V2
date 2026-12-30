/* Tokenizer and recursive descent parser for the shell grammar. */
#include "sh.h"

enum { T_EOF, T_WORD, T_IONUM, T_NL, T_SEMI, T_AMP, T_PIPE, T_AND, T_OR, T_LPAR, T_RPAR, T_DSEMI, T_SEMIAMP,
       T_LESS, T_GREAT, T_DLESS, T_DGREAT, T_LESSAND, T_GREATAND, T_LESSGREAT, T_DLESSDASH, T_CLOBBER };
struct Parser {
    char *buf; size_t len, pos, cap;
    FILE *file; int interactive, eof;
    int tok; char *word; int peeked;
    Redir *here[32]; int strip[32], nhere;
    sigjmp_buf err;
    int alias_depth; size_t alias_end;
    int continuation, noalias;
};

static int more(Parser *p) {          /* read one more line from the file */
    if (!p->file || p->eof) return 0;
    if (p->interactive) {
        const char *ps = getvar(p->continuation ? "PS2" : "PS1");
        fputs(ps ? ps : p->continuation ? "> " : "$ ", stderr);
    }
    /* byte reads keep the descriptor offset exact for commands sharing the input */
    int c, got = 0;
    while ((c = getc(p->file)) != EOF) {
        if (p->len + 2 > p->cap) p->buf = xrealloc(p->buf, p->cap = p->cap * 2 + 256);
        p->buf[p->len++] = (char)c; got = 1;
        if (c == '\n') break;
    }
    if (!got) { p->eof = 1; return 0; }
    p->buf[p->len] = 0;
    if (sh.opt_v) { size_t s = p->len - 1; while (s && p->buf[s - 1] != '\n') s--; fputs(p->buf + s, stderr); }
    p->continuation = 1;
    return 1;
}
static int peekc(Parser *p) {
    if (p->pos >= p->len && !more(p)) return 0;
    return (unsigned char)p->buf[p->pos];
}
static int getch(Parser *p) { int c = peekc(p); if (c) p->pos++; return c; }

static void fail(Parser *p, const char *msg) {
    fprintf(stderr, "sh: syntax error: %s\n", msg);
    siglongjmp(p->err, 1);
}

typedef struct { char *s; size_t n, cap; } Text;
static void add(Text *t, int c) {
    if (t->n + 2 > t->cap) t->s = xrealloc(t->s, t->cap = t->cap * 2 + 32);
    t->s[t->n++] = (char)c; t->s[t->n] = 0;
}

static void scan_dollar(Parser *p, Text *t);
static void scan_backquote(Parser *p, Text *t) {
    int c;
    while ((c = getch(p)) != '`') {
        if (!c) fail(p, "unterminated `");
        add(t, c);
        if (c == '\\') { c = getch(p); if (c) add(t, c); }
    }
    add(t, '`');
}
static void scan_squote(Parser *p, Text *t) {
    int c;
    while ((c = getch(p)) != '\'') { if (!c) fail(p, "unterminated '"); add(t, c); }
    add(t, '\'');
}
static void scan_dquote(Parser *p, Text *t) {
    int c;
    while ((c = getch(p)) != '"') {
        if (!c) fail(p, "unterminated \"");
        add(t, c);
        if (c == '\\') { c = getch(p); if (c) add(t, c); }
        else if (c == '$') scan_dollar(p, t);
        else if (c == '`') scan_backquote(p, t);
    }
    add(t, '"');
}
static void parse_until_rparen(Parser *p);
/* copy a $(...) body: run the real parser over it to find the matching parenthesis */
static void scan_command(Parser *p, Text *t) {
    size_t start = p->pos;
    Redir *saved_here[32]; int saved_n = p->nhere, saved_strip[32];
    memcpy(saved_here, p->here, sizeof saved_here); memcpy(saved_strip, p->strip, sizeof saved_strip);
    int saved_peek = p->peeked, saved_tok = p->tok; char *saved_word = p->word;
    p->nhere = 0; p->peeked = 0;
    p->noalias++;
    parse_until_rparen(p);
    p->noalias--;
    for (size_t i = start; i < p->pos; i++) add(t, p->buf[i]);
    memcpy(p->here, saved_here, sizeof saved_here); memcpy(p->strip, saved_strip, sizeof saved_strip);
    p->nhere = saved_n; p->peeked = saved_peek; p->tok = saved_tok; p->word = saved_word;
}
static void scan_dollar(Parser *p, Text *t) {
    int c = peekc(p);
    if (c == '(') {
        p->pos++; add(t, '(');
        if (peekc(p) == '(') {                 /* arithmetic: match parentheses */
            int depth = 1;
            while (depth) {
                c = getch(p);
                if (!c) fail(p, "unterminated $((");
                add(t, c);
                if (c == '(') depth++; else if (c == ')') depth--;
            }
        } else scan_command(p, t);
    } else if (c == '{') {
        p->pos++; add(t, '{');
        while ((c = getch(p)) != '}') {
            if (!c) fail(p, "unterminated ${");
            add(t, c);
            if (c == '\\') { c = getch(p); if (c) add(t, c); }
            else if (c == '\'') scan_squote(p, t);
            else if (c == '"') scan_dquote(p, t);
            else if (c == '$') scan_dollar(p, t);
            else if (c == '`') scan_backquote(p, t);
        }
        add(t, '}');
    }
}

static void read_heredocs(Parser *p) {
    for (int i = 0; i < p->nhere; i++) {
        Redir *r = p->here[i];
        /* delimiter with quotes removed */
        Text d = {0}; add(&d, 0); d.n = 0;
        for (const char *s = r->word; *s; s++) {
            if (*s == '\'' || *s == '"') { r->quoted = 1; continue; }
            if (*s == '\\' && s[1]) { r->quoted = 1; s++; }
            add(&d, *s);
        }
        Text body = {0}; add(&body, 0); body.n = 0; body.s[0] = 0;
        for (;;) {
            Text line = {0}; add(&line, 0); line.n = 0; line.s[0] = 0;
            int c, any = 0;
            while ((c = getch(p))) { any = 1; if (c == '\n') break; add(&line, c); }
            if (!any) break;
            char *s = line.s;
            if (p->strip[i]) while (*s == '\t') s++;
            if (!strcmp(s, d.s)) { free(line.s); break; }
            for (; *s; s++) add(&body, *s);
            add(&body, '\n');
            free(line.s);
        }
        r->here = body.s;
        free(d.s);
    }
    p->nhere = 0;
}

static int lex(Parser *p) {
    int c;
    for (;;) {
        c = getch(p);
        if (c == ' ' || c == '\t') continue;
        if (c == '\\' && peekc(p) == '\n') { p->pos++; continue; }
        if (c == '#') { while ((c = peekc(p)) && c != '\n') p->pos++; continue; }
        break;
    }
    switch (c) {
    case 0: return T_EOF;
    case '\n': read_heredocs(p); return T_NL;
    case ';': if (peekc(p) == ';') { p->pos++; return T_DSEMI; } if (peekc(p) == '&') { p->pos++; return T_SEMIAMP; } return T_SEMI;
    case '&': if (peekc(p) == '&') { p->pos++; return T_AND; } return T_AMP;
    case '|': if (peekc(p) == '|') { p->pos++; return T_OR; } return T_PIPE;
    case '(': return T_LPAR;
    case ')': return T_RPAR;
    case '<':
        c = peekc(p);
        if (c == '<') { p->pos++; if (peekc(p) == '-') { p->pos++; return T_DLESSDASH; } return T_DLESS; }
        if (c == '&') { p->pos++; return T_LESSAND; }
        if (c == '>') { p->pos++; return T_LESSGREAT; }
        return T_LESS;
    case '>':
        c = peekc(p);
        if (c == '>') { p->pos++; return T_DGREAT; }
        if (c == '&') { p->pos++; return T_GREATAND; }
        if (c == '|') { p->pos++; return T_CLOBBER; }
        return T_GREAT;
    }
    Text t = {0};
    int digits = 1;
    for (;;) {
        if (!isdigit(c)) digits = 0;
        if (c == '\\') {
            int d = getch(p);
            if (d != '\n') { add(&t, c); if (d) add(&t, d); }
        } else {
            add(&t, c);
            if (c == '\'') scan_squote(p, &t);
            else if (c == '"') scan_dquote(p, &t);
            else if (c == '$') scan_dollar(p, &t);
            else if (c == '`') scan_backquote(p, &t);
        }
        c = peekc(p);
        if (!c || strchr(" \t\n;&|()<>", c)) break;
        p->pos++;
    }
    p->word = t.s ? t.s : xstrdup("");
    return digits && (c == '<' || c == '>') ? T_IONUM : T_WORD;
}
static int peek(Parser *p) { if (!p->peeked) p->tok = lex(p), p->peeked = 1; return p->tok; }
static void advance(Parser *p) { p->peeked = 0; }
static int accept(Parser *p, int t) { if (peek(p) != t) return 0; advance(p); return 1; }
static int isword(Parser *p, const char *w) { return peek(p) == T_WORD && !strcmp(p->word, w); }
static int acceptw(Parser *p, const char *w) { if (!isword(p, w)) return 0; advance(p); return 1; }
static void expectw(Parser *p, const char *w) { if (!acceptw(p, w)) { char m[64]; snprintf(m, sizeof m, "expected '%s'", w); fail(p, m); } }
static void newlines(Parser *p) { while (accept(p, T_NL)) {} }

static Node *mk(int type) { Node *n = xrealloc(NULL, sizeof *n); memset(n, 0, sizeof *n); n->type = type; return n; }
static void append(char ***v, int *n, char *w) {
    *v = xrealloc(*v, (size_t)(*n + 2) * sizeof **v);
    (*v)[(*n)++] = w; (*v)[*n] = NULL;
}
static Node *and_or(Parser *p);
static Node *command(Parser *p);
static int list_end(Parser *p) {
    int t = peek(p);
    if (t == T_EOF || t == T_RPAR || t == T_DSEMI || t == T_SEMIAMP) return 1;
    if (t != T_WORD) return 0;
    static const char *const stop[] = {"then", "else", "elif", "fi", "do", "done", "esac", "}"};
    for (int i = 0; i < 8; i++) if (!strcmp(p->word, stop[i])) return 1;
    return 0;
}
/* a compound list: commands separated by ; & or newlines */
static Node *list(Parser *p, int required) {
    Node *result = NULL;
    newlines(p);
    while (!list_end(p)) {
        Node *n = and_or(p);
        if (accept(p, T_AMP)) { Node *b = mk(N_BG); b->a = n; n = b; }
        else if (!accept(p, T_SEMI) && peek(p) != T_NL && !list_end(p)) fail(p, "unexpected token");
        newlines(p);
        if (result) { Node *s = mk(N_SEQ); s->a = result; s->b = n; result = s; } else result = n;
    }
    if (!result && required) fail(p, "missing command");
    return result ? result : mk(N_CMD);
}
static void parse_until_rparen(Parser *p) {
    list(p, 0);
    if (!accept(p, T_RPAR)) fail(p, "missing )");
}
static int redirect(Parser *p, Node *n) {
    int fd = -1;
    if (peek(p) == T_IONUM) { fd = atoi(p->word); advance(p); }
    int t = peek(p), op;
    switch (t) {
    case T_LESS: op = R_IN; break; case T_GREAT: op = R_OUT; break; case T_DGREAT: op = R_APPEND; break;
    case T_LESSAND: op = R_DUPIN; break; case T_GREATAND: op = R_DUPOUT; break; case T_LESSGREAT: op = R_RDWR; break;
    case T_CLOBBER: op = R_CLOBBER; break; case T_DLESS: case T_DLESSDASH: op = R_HERE; break;
    default: if (fd >= 0) fail(p, "bad redirection"); return 0;
    }
    advance(p);
    if (peek(p) != T_WORD && peek(p) != T_IONUM) fail(p, "missing redirection target");
    Redir *r = xrealloc(NULL, sizeof *r);
    memset(r, 0, sizeof *r);
    r->op = op; r->word = p->word;
    r->fd = fd >= 0 ? fd : (op == R_IN || op == R_DUPIN || op == R_RDWR || op == R_HERE) ? 0 : 1;
    advance(p);
    if (op == R_HERE) { if (p->nhere == 32) fail(p, "too many here-documents"); p->strip[p->nhere] = t == T_DLESSDASH; p->here[p->nhere++] = r; }
    Redir **tail = &n->redir;
    while (*tail) tail = &(*tail)->next;
    *tail = r;
    return 1;
}
static int isname(const char *s, size_t n) {
    if (!n || isdigit((unsigned char)*s)) return 0;
    for (size_t i = 0; i < n; i++) if (!isalnum((unsigned char)s[i]) && s[i] != '_') return 0;
    return 1;
}
static Node *if_clause(Parser *p) {
    Node *n = mk(N_IF);
    n->a = list(p, 1); expectw(p, "then");
    n->b = list(p, 1);
    if (acceptw(p, "elif")) n->c = if_clause(p);
    else { if (acceptw(p, "else")) n->c = list(p, 1); expectw(p, "fi"); }
    return n;
}
static Node *do_group(Parser *p) {
    expectw(p, "do");
    Node *b = list(p, 1);
    expectw(p, "done");
    return b;
}
static Node *compound(Parser *p) {
    Node *n;
    if (accept(p, T_LPAR)) {
        n = mk(N_SUB); n->a = list(p, 1);
        if (!accept(p, T_RPAR)) fail(p, "missing )");
    } else if (acceptw(p, "{")) {
        n = mk(N_GROUP); n->a = list(p, 1); expectw(p, "}");
    } else if (acceptw(p, "if")) n = if_clause(p);
    else if (isword(p, "while") || isword(p, "until")) {
        n = mk(p->word[0] == 'w' ? N_WHILE : N_UNTIL); advance(p);
        n->a = list(p, 1); n->b = do_group(p);
    } else if (acceptw(p, "for")) {
        n = mk(N_FOR);
        if (peek(p) != T_WORD || !isname(p->word, strlen(p->word))) fail(p, "bad for loop variable");
        n->name = p->word; advance(p);
        newlines(p);
        if (acceptw(p, "in")) {
            n->has_in = 1;
            while (peek(p) == T_WORD || peek(p) == T_IONUM) { append(&n->words, &n->nwords, p->word); advance(p); }
            if (!accept(p, T_SEMI) && peek(p) != T_NL) fail(p, "bad for loop");
        } else accept(p, T_SEMI);
        newlines(p);
        n->a = do_group(p);
    } else if (acceptw(p, "case")) {
        n = mk(N_CASE);
        if (peek(p) != T_WORD) fail(p, "missing case word");
        n->name = p->word; advance(p);
        newlines(p); expectw(p, "in"); newlines(p);
        Case **tail = &n->cases;
        while (!acceptw(p, "esac")) {
            Case *c = xrealloc(NULL, sizeof *c); memset(c, 0, sizeof *c);
            accept(p, T_LPAR);
            do {
                if (peek(p) != T_WORD) fail(p, "bad case pattern");
                append(&c->pat, &c->npat, p->word); advance(p);
            } while (accept(p, T_PIPE));
            if (!accept(p, T_RPAR)) fail(p, "missing ) in case");
            c->body = list(p, 0);
            *tail = c; tail = &c->next;
            if (accept(p, T_SEMIAMP)) c->fall = 1;
            else if (!accept(p, T_DSEMI)) { newlines(p); expectw(p, "esac"); break; }
            newlines(p);
        }
    } else return NULL;
    while (redirect(p, n)) {}
    return n;
}
static int starts_compound(Parser *p) {
    if (peek(p) == T_LPAR) return 1;
    return isword(p, "{") || isword(p, "if") || isword(p, "while") || isword(p, "until") || isword(p, "for") || isword(p, "case");
}
/* replace the just-read command word by its alias text */
static int alias(Parser *p) {
    if (p->noalias) return 0;
    if (p->alias_depth > 16 && p->pos < p->alias_end) return 0;
    const char *a = find_alias(p->word);
    if (!a) return 0;
    if (p->pos >= p->alias_end) p->alias_depth = 0;
    p->alias_depth++;
    size_t al = strlen(a), rest = p->len - p->pos;
    if (p->len + al + 1 > p->cap) p->buf = xrealloc(p->buf, p->cap = (p->len + al) * 2 + 16);
    memmove(p->buf + p->pos + al, p->buf + p->pos, rest);
    memcpy(p->buf + p->pos, a, al);
    p->len += al; p->buf[p->len] = 0;
    p->alias_end = p->pos + al;
    advance(p);
    return 1;
}
static Node *command(Parser *p) {
    if (starts_compound(p)) return compound(p);
    Node *n = mk(N_CMD);
    for (;;) {
        if (redirect(p, n)) continue;
        if (peek(p) != T_WORD) break;
        char *w = p->word;
        if (!n->nwords) {
            char *eq = strchr(w, '=');
            if (eq && isname(w, (size_t)(eq - w))) { append(&n->assigns, &n->nassigns, w); advance(p); continue; }
            if (!strchr(w, '\'') && !strchr(w, '"') && !strchr(w, '\\') && alias(p)) {
                if (starts_compound(p) && !n->nassigns && !n->redir) return compound(p);
                continue;
            }
        }
        append(&n->words, &n->nwords, w); advance(p);
        if (n->nwords == 1 && !n->nassigns && !n->redir && accept(p, T_LPAR)) {   /* function definition */
            if (!accept(p, T_RPAR)) fail(p, "missing ) after (");
            if (!isname(w, strlen(w))) fail(p, "bad function name");
            newlines(p);
            Node *f = mk(N_FUNC);
            f->name = w;
            f->a = compound(p);
            if (!f->a) fail(p, "function body must be a compound command");
            return f;
        }
    }
    if (!n->nwords && !n->nassigns && !n->redir) fail(p, "unexpected token");
    return n;
}
static Node *pipeline(Parser *p) {
    int bang = 0;
    while (acceptw(p, "!")) bang = !bang;
    Node *n = command(p);
    while (accept(p, T_PIPE)) {
        newlines(p);
        Node *q = mk(N_PIPE); q->a = n; q->b = command(p); n = q;
    }
    if (bang) { Node *q = mk(N_NOT); q->a = n; n = q; }
    return n;
}
static Node *and_or(Parser *p) {
    Node *n = pipeline(p);
    while (peek(p) == T_AND || peek(p) == T_OR) {
        Node *q = mk(peek(p) == T_AND ? N_AND : N_OR);
        advance(p); newlines(p);
        q->a = n; q->b = pipeline(p); n = q;
    }
    return n;
}

Parser *parser_new(const char *text) {
    Parser *p = xrealloc(NULL, sizeof *p);
    memset(p, 0, sizeof *p);
    p->len = strlen(text); p->cap = p->len + 1;
    p->buf = xstrdup(text);
    return p;
}
Parser *parser_file(FILE *f, int interactive) {
    Parser *p = parser_new("");
    p->file = f; p->interactive = interactive;
    return p;
}
/* one complete line's worth of commands */
int parser_next(Parser *p, Node **out) {
    if (sigsetjmp(p->err, 0)) {
        p->pos = p->len; p->peeked = 0; p->nhere = 0;
        return -1;
    }
    p->continuation = 0;
    while (accept(p, T_NL)) p->continuation = 0;
    if (peek(p) == T_EOF) return 0;
    Node *result = NULL;
    for (;;) {
        Node *n = and_or(p);
        if (accept(p, T_AMP)) { Node *b = mk(N_BG); b->a = n; n = b; }
        else if (!accept(p, T_SEMI) && peek(p) != T_NL && peek(p) != T_EOF) fail(p, "unexpected token");
        if (result) { Node *s = mk(N_SEQ); s->a = result; s->b = n; result = s; } else result = n;
        if (accept(p, T_NL) || peek(p) == T_EOF) break;
    }
    *out = result;
    return 1;
}
void parser_free(Parser *p) { free(p->buf); free(p); }
/* s points after "$(": returns the matching ')', found by parsing the commands in between */
const char *parser_skip_subst(const char *s) {
    Parser *p = parser_new(s);
    const char *end = s + p->len;
    p->noalias = 1;
    if (!sigsetjmp(p->err, 0)) { parse_until_rparen(p); end = s + p->pos - 1; }
    parser_free(p);
    return end;
}
