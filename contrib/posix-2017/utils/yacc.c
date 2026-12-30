/* yacc: LALR(1) parser generator. LR(0) automaton, then lookaheads by propagation. */
#include "common.h"

enum { MAXSYM = 2000, MAXRULE = 3000, MAXSTATE = 6000, WORDS = (MAXSYM + 31) / 32 };
typedef struct { char *name, *tag; int token, value, prec, assoc, lhs_used; } Symbol;   /* assoc: 1 left 2 right 3 nonassoc */
typedef struct { int lhs, *rhs, n, prec, line; char *action; int used; } Rule;
static Symbol sym[MAXSYM]; static int nsym;
static Rule rule[MAXRULE]; static int nrule;
static char *text; static size_t pos; static int line = 1;
static const char *sym_prefix = "yy", *file_prefix = "y";
static int dflag, vflag, tflag, lflag;
static FILE *code, *header_out;
static char *prologue, *union_body; static size_t prologue_len;
static FILE *prologue_f;
static int start = -1, expect_value = 256;
static const char *input_name;

static void fail(const char *msg) { die(1, "%s:%d: %s", input_name, line, msg); }
static int lookup(const char *name) {
    for (int i = 0; i < nsym; i++) if (!strcmp(sym[i].name, name)) return i;
    if (nsym == MAXSYM) fail("too many symbols");
    sym[nsym] = (Symbol){xstrdup(name), NULL, 0, -1, 0, 0, 0};
    return nsym++;
}
static void skip(void) {
    for (;;) {
        char c = text[pos];
        if (c == '\n') line++, pos++;
        else if (isspace((unsigned char)c) || c == ',') pos++;
        else if (c == '/' && text[pos + 1] == '*') { for (pos += 2; text[pos] && !(text[pos] == '*' && text[pos + 1] == '/'); pos++) if (text[pos] == '\n') line++; if (text[pos]) pos += 2; }
        else if (c == '/' && text[pos + 1] == '/') while (text[pos] && text[pos] != '\n') pos++;
        else return;
    }
}
/* copy a C comment, string or character constant */
static int copy_literal(FILE *f) {
    char c = text[pos];
    if (c == '/' && text[pos + 1] == '*') {
        while (text[pos] && !(text[pos] == '*' && text[pos + 1] == '/')) { if (text[pos] == '\n') line++; putc(text[pos++], f); }
        if (text[pos]) putc(text[pos++], f), putc(text[pos++], f);
        return 1;
    }
    if (c == '/' && text[pos + 1] == '/') { while (text[pos] && text[pos] != '\n') putc(text[pos++], f); return 1; }
    if (c == '"' || c == '\'') {
        putc(text[pos++], f);
        while (text[pos] && text[pos] != c) { if (text[pos] == '\\' && text[pos + 1]) putc(text[pos++], f); putc(text[pos++], f); }
        if (text[pos]) putc(text[pos++], f);
        return 1;
    }
    return 0;
}
static int isname(char c) { return isalnum((unsigned char)c) || c == '_' || c == '.'; }
static char *word(void) {
    size_t s = pos;
    while (isname(text[pos])) pos++;
    return strndup(text + s, pos - s);
}
static char *tag(void) {
    skip();
    if (text[pos] != '<') return NULL;
    size_t s = ++pos;
    while (text[pos] && text[pos] != '>') pos++;
    char *t = strndup(text + s, pos - s);
    if (text[pos]) pos++;
    return t;
}
static int literal_value(const char *s) {
    if (s[0] != '\\') return (unsigned char)s[0];
    switch (s[1]) {
    case 'n': return '\n'; case 't': return '\t'; case 'r': return '\r'; case 'b': return '\b'; case 'f': return '\f'; case 'v': return '\v'; case 'a': return '\a';
    case 'x': return (int)strtol(s + 2, NULL, 16);
    }
    if (s[1] >= '0' && s[1] <= '7') return (int)strtol(s + 1, NULL, 8);
    return (unsigned char)s[1];
}
/* a token: identifier or character literal. Returns the symbol or -1 */
static int symbol(void) {
    skip();
    if (text[pos] == '\'') {
        size_t s = pos++;
        while (text[pos] && text[pos] != '\'') { if (text[pos] == '\\') pos++; pos++; }
        pos++;
        char *name = strndup(text + s, pos - s);
        int k = lookup(name);
        sym[k].token = 1; sym[k].value = literal_value(name + 1);
        return k;
    }
    if (!isname(text[pos]) || isdigit((unsigned char)text[pos])) return -1;
    char *n = word();
    int k = lookup(n);
    free(n);
    return k;
}
static void declarations(void) {
    int precedence = 0;
    for (;;) {
        skip();
        if (!text[pos]) fail("missing %%");
        if (!strncmp(text + pos, "%%", 2)) { pos += 2; return; }
        if (!strncmp(text + pos, "%{", 2)) {
            pos += 2;
            while (text[pos] && strncmp(text + pos, "%}", 2)) if (!copy_literal(prologue_f)) { if (text[pos] == '\n') line++; putc(text[pos++], prologue_f); }
            pos += 2;
            continue;
        }
        if (text[pos] != '%') { if (text[pos] == ';') { pos++; continue; } fail("syntax error in declarations"); }
        pos++;
        char *d = word();
        if (!strcmp(d, "union")) {
            skip();
            if (text[pos] != '{') fail("%union needs braces");
            char *b = NULL; size_t n = 0; FILE *f = open_memstream(&b, &n);
            int depth = 0;
            do {
                if (copy_literal(f)) continue;
                if (text[pos] == '{') depth++; else if (text[pos] == '}') depth--; else if (text[pos] == '\n') line++;
                putc(text[pos++], f);
            } while (depth && text[pos]);
            fclose(f);
            union_body = b;
        } else if (!strcmp(d, "start")) { start = symbol(); }
        else if (!strcmp(d, "type")) {
            char *t = tag(); int k;
            while ((skip(), text[pos] != '%') && (k = symbol()) >= 0) sym[k].tag = t;
        } else if (!strcmp(d, "token") || !strcmp(d, "left") || !strcmp(d, "right") || !strcmp(d, "nonassoc")) {
            int assoc = !strcmp(d, "left") ? 1 : !strcmp(d, "right") ? 2 : !strcmp(d, "nonassoc") ? 3 : 0;
            if (assoc) precedence++;
            char *t = tag(); int k;
            while ((skip(), text[pos] != '%') && (k = symbol()) >= 0) {
                sym[k].token = 1;
                if (t) sym[k].tag = t;
                if (assoc) sym[k].prec = precedence, sym[k].assoc = assoc;
                skip();
                if (isdigit((unsigned char)text[pos])) sym[k].value = (int)strtol(text + pos, NULL, 10), pos += strspn(text + pos, "0123456789");
            }
        } else if (!strcmp(d, "expect")) { skip(); expect_value = atoi(text + pos); pos += strspn(text + pos, "0123456789"); }
        else fail("unknown declaration");
        free(d);
    }
}
static int add_rule(int lhs, int *rhs, int n, int prec, char *action) {
    if (nrule == MAXRULE) fail("too many rules");
    int *r = xrealloc(NULL, (size_t)(n + 1) * sizeof *r);
    memcpy(r, rhs, (size_t)n * sizeof *r);
    rule[nrule] = (Rule){lhs, r, n, prec, line, action, 0};
    return nrule++;
}
/* translate $$ and $n. count = number of symbols to the left of the action */
static char *action_text(int lhs, const int *rhs, int count) {
    char *b = NULL; size_t n = 0; FILE *f = open_memstream(&b, &n);
    int depth = 0, at = line;
    do {
        if (copy_literal(f)) continue;
        char c = text[pos];
        if (!c) fail("unterminated action");
        if (c == '$') {
            pos++;
            char *t = NULL;
            if (text[pos] == '<') t = tag();
            if (text[pos] == '$') {
                pos++;
                const char *use = t ? t : lhs >= 0 ? sym[lhs].tag : NULL;
                if (union_body && !use) fail("$$ has no declared type");
                if (use) fprintf(f, "yyval.%s", use); else fputs("yyval", f);
            } else {
                char *e;
                long k = strtol(text + pos, &e, 10);
                if (e == text + pos) fail("bad $ reference");
                pos = (size_t)(e - text);
                if (k > count) fail("$n out of range");
                const char *use = t ? t : k > 0 ? sym[rhs[k - 1]].tag : NULL;
                if (union_body && !use) fail("$n has no declared type");
                fprintf(f, "yyvsp[%ld]", k - count);
                if (use) fprintf(f, ".%s", use);
            }
            continue;
        }
        if (c == '{') depth++; else if (c == '}') depth--; else if (c == '\n') line++;
        putc(c, f); pos++;
    } while (depth);
    fclose(f);
    char *r = xrealloc(NULL, n + 64 + strlen(input_name));
    if (lflag) strcpy(r, b); else sprintf(r, "\n#line %d \"%s\"\n%s", at, input_name, b);
    free(b);
    return r;
}
static void grammar(void) {
    int lhs = -1, rhs[256], n = 0, prec = 0, mids = 0;
    char *pending = NULL;
    add_rule(0, rhs, 0, 0, NULL);                /* slot for $accept -> start */
    for (;;) {
        skip();
        if (!text[pos] || !strncmp(text + pos, "%%", 2)) break;
        size_t save = pos; int save_line = line;
        int k = symbol();
        if (k >= 0) {
            skip();
            if (text[pos] == ':') {              /* start of a new rule */
                pos++;
                if (lhs >= 0) add_rule(lhs, rhs, n, prec, pending);
                lhs = k; n = 0; prec = 0; pending = NULL;
                if (sym[k].token) fail("token on the left side of a rule");
                sym[k].lhs_used = 1;
                if (start < 0) start = k;
                continue;
            }
        } else pos = save, line = save_line;
        if (lhs < 0) fail("expected a rule");
        if (k >= 0 || text[pos] == '{') {
            if (pending) {                        /* a mid-rule action becomes an empty nonterminal */
                char name[24]; snprintf(name, sizeof name, "$$%d", ++mids);
                int m = lookup(name);
                sym[m].lhs_used = 1;
                /* its text was translated with the symbols to its left */
                add_rule(m, rhs, 0, 0, pending);
                pending = NULL;
                if (n == 256) fail("rule too long");
                rhs[n++] = m;
            }
            if (k >= 0) { if (n == 256) fail("rule too long"); rhs[n++] = k; if (sym[k].token && sym[k].prec) prec = sym[k].prec; }
            else {
                /* decide now whether this is a final action: it affects the type of $$ */
                size_t p0 = pos; int l0 = line, depth = 0;
                FILE *sink = fopen("/dev/null", "w");
                do { if (copy_literal(sink)) continue; if (text[pos] == '{') depth++; else if (text[pos] == '}') depth--; else if (text[pos] == '\n') line++; pos++; } while (depth && text[pos]);
                fclose(sink);
                skip();
                int final = !text[pos] || text[pos] == '|' || text[pos] == ';' || !strncmp(text + pos, "%%", 2) || !strncmp(text + pos, "%prec", 5);
                if (!final) { size_t p1 = pos; int l1 = line; int q = symbol(); if (q >= 0) { skip(); final = text[pos] == ':'; } pos = p1; line = l1; }
                pos = p0; line = l0;
                pending = action_text(final ? lhs : -1, rhs, n);
            }
        } else if (text[pos] == '|') { pos++; add_rule(lhs, rhs, n, prec, pending); n = 0; prec = 0; pending = NULL; }
        else if (text[pos] == ';') pos++;
        else if (!strncmp(text + pos, "%prec", 5)) {
            pos += 5;
            int t = symbol();
            if (t < 0 || !sym[t].token) fail("%prec needs a token");
            prec = sym[t].prec;
        } else fail("syntax error in rules");
    }
    if (lhs >= 0) add_rule(lhs, rhs, n, prec, pending);
    if (nrule == 1) fail("no rules");
}

/* ---- LR(0) and LALR(1) ---- */
typedef unsigned Set[WORDS];
static int nwords, ntok;
static int set_has(const unsigned *s, int i) { return s[i / 32] >> (i % 32) & 1; }
static int set_add(unsigned *s, int i) { if (set_has(s, i)) return 0; s[i / 32] |= 1u << (i % 32); return 1; }
static int set_union(unsigned *a, const unsigned *b) { int c = 0; for (int i = 0; i < nwords; i++) if (b[i] & ~a[i]) a[i] |= b[i], c = 1; return c; }
static int *tok_index, *tok_sym;                 /* symbol <-> terminal number */
static char *nullable; static Set *first;
typedef struct { int rule, dot; } Item;
typedef struct { Item *kernel; int nk; unsigned **look; int *go; } State;   /* go[sym] = next state */
static State *state; static int nstate;
static int **rules_of; static int *nrules_of;
/* closure of a state's kernel: items and their lookaheads */
static Item cl[MAXRULE * 4]; static unsigned (*cla)[WORDS]; static int ncl;
static void first_of(const Rule *r, int from, const unsigned *follow, unsigned *out) {
    memset(out, 0, sizeof(Set));
    int i = from;
    for (; i < r->n; i++) { set_union(out, first[r->rhs[i]]); if (!nullable[r->rhs[i]]) return; }
    set_union(out, follow);
}
static void closure(const State *s) {
    ncl = 0;
    static int *where; static int wcap;
    if (wcap < nrule) where = xrealloc(where, (size_t)(wcap = nrule) * sizeof *where);
    for (int i = 0; i < nrule; i++) where[i] = -1;
    for (int i = 0; i < s->nk; i++) { cl[ncl] = s->kernel[i]; memcpy(cla[ncl], s->look[i], sizeof(Set)); if (!s->kernel[i].dot) where[s->kernel[i].rule] = ncl; ncl++; }
    for (int changed = 1; changed;) {
        changed = 0;
        for (int i = 0; i < ncl; i++) {
            const Rule *r = &rule[cl[i].rule];
            if (cl[i].dot >= r->n || sym[r->rhs[cl[i].dot]].token) continue;
            int b = r->rhs[cl[i].dot];
            Set la; first_of(r, cl[i].dot + 1, cla[i], la);
            for (int k = 0; k < nrules_of[b]; k++) {
                int q = rules_of[b][k];
                if (where[q] < 0) { where[q] = ncl; cl[ncl] = (Item){q, 0}; memset(cla[ncl], 0, sizeof(Set)); ncl++; changed = 1; }
                changed |= set_union(cla[where[q]], la);
            }
        }
    }
}
static int item_cmp(const void *a, const void *b) { const Item *x = a, *y = b; return x->rule != y->rule ? x->rule - y->rule : x->dot - y->dot; }
static int find_state(Item *k, int n) {
    for (int i = 0; i < nstate; i++) if (state[i].nk == n && !memcmp(state[i].kernel, k, (size_t)n * sizeof *k)) return i;
    if (nstate == MAXSTATE) die(1, "too many states");
    state[nstate].kernel = xrealloc(NULL, (size_t)n * sizeof *k);
    memcpy(state[nstate].kernel, k, (size_t)n * sizeof *k);
    state[nstate].nk = n;
    state[nstate].look = xrealloc(NULL, (size_t)n * sizeof(unsigned *));
    for (int i = 0; i < n; i++) state[nstate].look[i] = calloc(WORDS, sizeof(unsigned));
    state[nstate].go = xrealloc(NULL, (size_t)nsym * sizeof(int));
    for (int i = 0; i < nsym; i++) state[nstate].go[i] = -1;
    return nstate++;
}
static void build(void) {
    state = calloc(MAXSTATE, sizeof *state);
    cla = calloc(MAXRULE * 4, sizeof *cla);
    Item init = {0, 0};
    find_state(&init, 1);
    Item *k = xrealloc(NULL, MAXRULE * sizeof *k * 4);
    for (int i = 0; i < nstate; i++) {
        closure(&state[i]);
        for (int s = 0; s < nsym; s++) {
            int n = 0;
            for (int j = 0; j < ncl; j++) {
                const Rule *r = &rule[cl[j].rule];
                if (cl[j].dot < r->n && r->rhs[cl[j].dot] == s) k[n++] = (Item){cl[j].rule, cl[j].dot + 1};
            }
            if (!n) continue;
            qsort(k, (size_t)n, sizeof *k, item_cmp);
            state[i].go[s] = find_state(k, n);
        }
    }
    /* propagate lookaheads until nothing changes */
    set_add(state[0].look[0], 0);                /* end of input */
    for (int changed = 1; changed;) {
        changed = 0;
        for (int i = 0; i < nstate; i++) {
            closure(&state[i]);
            for (int j = 0; j < ncl; j++) {
                const Rule *r = &rule[cl[j].rule];
                if (cl[j].dot >= r->n) continue;
                State *t = &state[state[i].go[r->rhs[cl[j].dot]]];
                for (int m = 0; m < t->nk; m++)
                    if (t->kernel[m].rule == cl[j].rule && t->kernel[m].dot == cl[j].dot + 1) changed |= set_union(t->look[m], cla[j]);
            }
        }
    }
}

/* ---- tables and output ---- */
static void emit_array(const char *type, const char *name, const int *v, int n) {
    fprintf(code, "static const %s %s%s[] = {", type, "yy", name);
    for (int i = 0; i < n; i++) fprintf(code, "%s%d,", i % 16 ? " " : "\n    ", v[i]);
    fputs("\n};\n", code);
}
static const char *skeleton =
"#ifndef YYMAXDEPTH\n#define YYMAXDEPTH 10000\n#endif\n"
"#define yyerrok (yyerrflag = 0)\n#define yyclearin (yychar = -1)\n#define YYABORT goto yyabortlab\n#define YYACCEPT goto yyacceptlab\n#define YYERROR goto yyerrlab1\n#define YYRECOVERING() (!!yyerrflag)\n"
"int yyparse(void)\n{\n"
"    static int yyss[YYMAXDEPTH]; static YYSTYPE yyvs[YYMAXDEPTH];\n"
"    int yystate = 0, yyn, yym, yytok = 0, yyerrflag = 0;\n    int *yyssp = yyss; YYSTYPE *yyvsp = yyvs; YYSTYPE yyval;\n"
"    memset(&yyval, 0, sizeof yyval);\n    yychar = -1; yynerrs = 0; *yyssp = 0; *yyvsp = yyval;\n"
"yyloop:\n"
"    yyn = yydefred[yystate];\n"
"    if (yystate == YYFINAL) {\n        if (yychar < 0) { yychar = yylex(); if (yychar < 0) yychar = 0; }\n        if (yychar == 0) goto yyacceptlab;\n    }\n"
"    if (yyconsistent[yystate]) goto yyreduce;\n"
"    if (yychar < 0) {\n        yychar = yylex();\n        if (yychar < 0) yychar = 0;\n"
"#if YYDEBUG\n        if (yydebug) fprintf(stderr, \"yydebug: state %d, reading %d\\n\", yystate, yychar);\n#endif\n    }\n"
"    yytok = yychar <= YYMAXTOKEN ? yytranslate[yychar] : YYUNDEF;\n"
"    for (yym = yyindex[yystate]; yym < yyindex[yystate + 1]; yym++)\n        if (yytable[yym * 2] == yytok) break;\n"
"    if (yym < yyindex[yystate + 1]) {\n"
"        yyn = yytable[yym * 2 + 1];\n"
"        if (yyn > 0) {\n            if (yyssp >= yyss + YYMAXDEPTH - 1) goto yyoverflow;\n            *++yyssp = yystate = yyn - 1; *++yyvsp = yylval; yychar = -1;\n            if (yyerrflag) yyerrflag--;\n            goto yyloop;\n        }\n"
"        if (yyn < 0) { yyn = -yyn; goto yyreduce; }\n        goto yyerrlab;            /* nonassociative */\n    }\n"
"    if ((yyn = yydefred[yystate])) goto yyreduce;\n"
"yyerrlab:\n"
"    if (!yyerrflag) { yyerror(\"syntax error\"); yynerrs++; }\n"
"    if (yyerrflag == 3) {           /* discard the lookahead that keeps failing */\n        if (yychar == 0) goto yyabortlab;\n        yychar = -1;\n        goto yyloop;\n    }\n"
"yyerrlab1:\n    yyerrflag = 3;\n"
"    for (;;) {                      /* pop to a state that shifts 'error' */\n"
"        for (yym = yyindex[yystate]; yym < yyindex[yystate + 1]; yym++)\n            if (yytable[yym * 2] == YYERRTOK && yytable[yym * 2 + 1] > 0) break;\n"
"        if (yym < yyindex[yystate + 1]) break;\n        if (yyssp == yyss) goto yyabortlab;\n        yystate = *--yyssp; yyvsp--;\n    }\n"
"    *++yyssp = yystate = yytable[yym * 2 + 1] - 1; *++yyvsp = yylval;\n    goto yyloop;\n"
"yyreduce:\n    if (0) goto yyerrlab1;\n"
"    yym = yylen[yyn];\n    if (yym) yyval = yyvsp[1 - yym]; else memset(&yyval, 0, sizeof yyval);\n"
"#if YYDEBUG\n    if (yydebug) fprintf(stderr, \"yydebug: reducing by rule %d\\n\", yyn);\n#endif\n"
"    switch (yyn) {\n";
static const char *skeleton_end =
"    }\n    yyssp -= yym; yyvsp -= yym;\n    yystate = *yyssp;\n    yym = yylhs[yyn];\n"
"    for (yyn = yygindex[yym]; yyn < yygindex[yym + 1] - 1; yyn++)\n        if (yygtable[yyn * 2] == yystate) break;\n"
"    yystate = yygtable[yyn * 2 + 1];\n"
"    if (yyssp >= yyss + YYMAXDEPTH - 1) goto yyoverflow;\n    *++yyssp = yystate; *++yyvsp = yyval;\n    goto yyloop;\n"
"yyoverflow:\n    yyerror(\"yacc stack overflow\");\nyyabortlab:\n    return 1;\nyyacceptlab:\n    return 0;\n}\n";

static void put_item(FILE *f, Item it) {
    const Rule *r = &rule[it.rule];
    fprintf(f, "\t%s :", sym[r->lhs].name);
    for (int i = 0; i <= r->n; i++) { if (i == it.dot) fputs(" .", f); if (i < r->n) fprintf(f, " %s", sym[r->rhs[i]].name); }
    fprintf(f, "  (%d)\n", it.rule);
}
static void generate(void) {
    FILE *v = NULL;
    char name[PATH_MAX];
    if (vflag) { snprintf(name, sizeof name, "%s.output", file_prefix); v = fopen(name, "w"); if (!v) die(1, "cannot create %s", name); }
    int *index = xrealloc(NULL, (size_t)(nstate + 1) * sizeof *index), *table = NULL, nt = 0, cap = 0;
    int *defred = calloc((size_t)nstate, sizeof *defred), *consistent = calloc((size_t)nstate, sizeof *consistent);
    int sr = 0, rr = 0;
    int *act = xrealloc(NULL, (size_t)ntok * sizeof *act), *seen = xrealloc(NULL, (size_t)ntok * sizeof *seen);
    for (int s = 0; s < nstate; s++) {
        closure(&state[s]);
        memset(act, 0, (size_t)ntok * sizeof *act); memset(seen, 0, (size_t)ntok * sizeof *seen);
        int nshift = 0;
        if (v) { fprintf(v, "state %d\n", s); for (int i = 0; i < state[s].nk; i++) put_item(v, state[s].kernel[i]); fputc('\n', v); }
        for (int t = 0; t < ntok; t++) if (state[s].go[tok_sym[t]] >= 0) act[t] = state[s].go[tok_sym[t]] + 1, seen[t] = 1, nshift++;
        for (int j = 0; j < ncl; j++) {
            int q = cl[j].rule;
            if (cl[j].dot < rule[q].n) continue;
            for (int t = 0; t < ntok; t++) {
                if (!set_has(cla[j], t)) continue;
                if (!seen[t]) { act[t] = -(q + 1); seen[t] = 1; continue; }
                if (act[t] > 0) {                 /* shift/reduce */
                    int tp = sym[tok_sym[t]].prec, rp = rule[q].prec;
                    if (tp && rp) {
                        if (rp > tp || (rp == tp && sym[tok_sym[t]].assoc == 1)) act[t] = -(q + 1);
                        else if (rp == tp && sym[tok_sym[t]].assoc == 3) act[t] = 0;
                    } else { sr++; if (v) fprintf(v, "\tshift/reduce conflict on %s (shift chosen over rule %d)\n", sym[tok_sym[t]].name, q); }
                } else if (act[t] < 0) {          /* reduce/reduce: the earlier rule wins */
                    rr++;
                    if (v) fprintf(v, "\treduce/reduce conflict on %s (rules %d and %d)\n", sym[tok_sym[t]].name, -act[t] - 1, q);
                    if (-(q + 1) > act[t]) act[t] = -(q + 1);
                }
            }
        }
        /* default reduction: the most frequent one */
        int best = 0, bestn = 0;
        for (int t = 0; t < ntok; t++) {
            if (!seen[t] || act[t] >= 0) continue;
            int n = 0; for (int u = 0; u < ntok; u++) n += seen[u] && act[u] == act[t];
            if (n > bestn) bestn = n, best = -act[t] - 1;
        }
        index[s] = nt / 2;
        int entries = 0;
        for (int t = 0; t < ntok; t++) {
            if (!seen[t]) continue;
            if (act[t] < 0) rule[-act[t] - 1].used = 1;
            if (act[t] < 0 && -act[t] - 1 == best) continue;
            if (nt + 2 > cap) table = xrealloc(table, (size_t)(cap = cap * 2 + 256) * sizeof *table);
            /* shift: state+1; reduce: -rule (rule indexes are stored one-based less one); error: 0 */
            table[nt++] = t; table[nt++] = act[t] > 0 ? act[t] : act[t] < 0 ? -(-act[t] - 1) : 0;
            entries++;
            if (v) { if (act[t] > 0) fprintf(v, "\t%s\tshift %d\n", sym[tok_sym[t]].name, act[t] - 1); else if (act[t] < 0) fprintf(v, "\t%s\treduce %d\n", sym[tok_sym[t]].name, -act[t] - 1); else fprintf(v, "\t%s\terror\n", sym[tok_sym[t]].name); }
        }
        defred[s] = best;
        consistent[s] = bestn && !nshift && !entries;
        if (v) {
            if (best) fprintf(v, "\t.\treduce %d\n", best); else fprintf(v, "\t.\terror\n");
            for (int y = 0; y < nsym; y++) if (!sym[y].token && state[s].go[y] >= 0) fprintf(v, "\t%s\tgoto %d\n", sym[y].name, state[s].go[y]);
            fputc('\n', v);
        }
    }
    index[nstate] = nt / 2;
    /* the accepting state reduces rule 0 at end of input */
    int accept_state = state[0].go[start];
    if (sr && sr != expect_value) fprintf(stderr, "yacc: %d shift/reduce conflict%s\n", sr, sr == 1 ? "" : "s");
    if (rr) fprintf(stderr, "yacc: %d reduce/reduce conflict%s\n", rr, rr == 1 ? "" : "s");
    int unused = 0;
    rule[0].used = 1;
    for (int i = 1; i < nrule; i++) if (!rule[i].used) unused++;
    if (unused) fprintf(stderr, "yacc: %d rule%s never reduced\n", unused, unused == 1 ? "" : "s");

    /* gotos by nonterminal */
    int *nt_index = xrealloc(NULL, (size_t)nsym * sizeof *nt_index), nnt = 0;
    for (int y = 0; y < nsym; y++) if (!sym[y].token) nt_index[y] = nnt++;
    int *gindex = xrealloc(NULL, (size_t)(nnt + 1) * sizeof *gindex), *gtable = NULL, ng = 0, gcap = 0, m = 0;
    for (int y = 0; y < nsym; y++) {
        if (sym[y].token) continue;
        gindex[m++] = ng / 2;
        for (int s = 0; s < nstate; s++) if (state[s].go[y] >= 0) {
            if (ng + 2 > gcap) gtable = xrealloc(gtable, (size_t)(gcap = gcap * 2 + 256) * sizeof *gtable);
            gtable[ng++] = s; gtable[ng++] = state[s].go[y];
        }
    }
    gindex[m] = ng / 2;

    int maxtok = 0;
    for (int t = 0; t < ntok; t++) if (sym[tok_sym[t]].value > maxtok) maxtok = sym[tok_sym[t]].value;
    int *translate = xrealloc(NULL, (size_t)(maxtok + 1) * sizeof *translate);
    for (int i = 0; i <= maxtok; i++) translate[i] = ntok;
    for (int t = 0; t < ntok; t++) translate[sym[tok_sym[t]].value] = t;

    fputs("#include <stdio.h>\n#include <string.h>\n", code);
    fwrite(prologue, 1, prologue_len, code);
    fputc('\n', code);
    FILE *defs[2] = {code, header_out};
    for (int k = 0; k < 2; k++) {
        FILE *f = defs[k];
        if (!f) continue;
        for (int i = 0; i < nsym; i++)
            if (sym[i].token && sym[i].name[0] != '\'' && strcmp(sym[i].name, "error") && strcmp(sym[i].name, "$end") && !strchr(sym[i].name, '.')) fprintf(f, "#define %s %d\n", sym[i].name, sym[i].value);
        fputs("#ifndef YYSTYPE_IS_DECLARED\n", f);
        if (union_body) fprintf(f, "typedef union %s YYSTYPE;\n", union_body); else fputs("#ifndef YYSTYPE\n#define YYSTYPE int\n#endif\n", f);
        fputs("#define YYSTYPE_IS_DECLARED 1\n#endif\n", f);
    }
    if (header_out) fprintf(header_out, "extern YYSTYPE %slval;\n", sym_prefix);
    static const char *const renamed[] = {"parse", "lex", "error", "lval", "char", "nerrs", "debug"};
    if (strcmp(sym_prefix, "yy")) for (int i = 0; i < 7; i++) fprintf(code, "#define yy%s %s%s\n", renamed[i], sym_prefix, renamed[i]);
    fprintf(code, "#ifndef YYDEBUG\n#define YYDEBUG %d\n#endif\nint yylex(void);\nint yyerror(const char *);\nYYSTYPE yylval;\nint yychar, yynerrs;\n#if YYDEBUG\nint yydebug;\n#endif\n", tflag);
    fprintf(code, "#define YYMAXTOKEN %d\n#define YYUNDEF %d\n#define YYERRTOK %d\n", maxtok, ntok, tok_index[lookup("error")]);
    int *lhs = xrealloc(NULL, (size_t)nrule * sizeof *lhs), *len = xrealloc(NULL, (size_t)nrule * sizeof *len);
    for (int i = 0; i < nrule; i++) lhs[i] = nt_index[rule[i].lhs], len[i] = rule[i].n;
    emit_array("short", "translate", translate, maxtok + 1);
    emit_array("short", "lhs", lhs, nrule);
    emit_array("short", "len", len, nrule);
    emit_array("short", "defred", defred, nstate);
    emit_array("char", "consistent", consistent, nstate);
    emit_array("int", "index", index, nstate + 1);
    if (!nt) { static int zero[2]; emit_array("short", "table", zero, 2); } else emit_array("short", "table", table, nt);
    emit_array("int", "gindex", gindex, nnt + 1);
    emit_array("short", "gtable", gtable, ng);
    /* state reached by shifting the start symbol accepts at end of input */
    fprintf(code, "#define YYFINAL %d\n", accept_state);
    fputs(skeleton, code);
    for (int i = 1; i < nrule; i++) if (rule[i].action) fprintf(code, "    case %d:\n%s\n        break;\n", i, rule[i].action);
    fputs(skeleton_end, code);
    if (v) { fprintf(v, "%d terminals, %d nonterminals, %d rules, %d states\n", ntok, nnt, nrule, nstate); fclose(v); }
}

int main(int argc, char **argv) {
    prog = "yacc";
    int c;
    while ((c = getopt(argc, argv, "b:dlp:tv")) != -1) {
        switch (c) {
        case 'b': file_prefix = optarg; break; case 'd': dflag = 1; break; case 'l': lflag = 1; break; case 'p': sym_prefix = optarg; break;
        case 't': tflag = 1; break; case 'v': vflag = 1; break; default: return 1;
        }
    }
    if (optind != argc - 1) die(1, "usage: yacc [-dltv] [-b prefix] [-p symprefix] grammar");
    input_name = argv[optind];
    FILE *f = input(input_name);
    if (!f) return 1;
    size_t n = 0, cap = 0; int ch;
    while ((ch = getc(f)) != EOF) { if (n + 2 > cap) text = xrealloc(text, cap = cap * 2 + 4096); text[n++] = (char)ch; }
    if (!text) die(1, "empty grammar");
    text[n] = 0;
    prologue_f = open_memstream(&prologue, &prologue_len);
    lookup("$accept"); sym[0].lhs_used = 1;
    int end = lookup("$end"); sym[end].token = 1; sym[end].value = 0;
    int err = lookup("error"); sym[err].token = 1; sym[err].value = 256;
    declarations();
    fclose(prologue_f);
    grammar();
    int goal[1] = {start};
    rule[0].rhs = xrealloc(NULL, sizeof goal); rule[0].rhs[0] = start; rule[0].n = 1; rule[0].lhs = 0;
    /* token numbers not given explicitly */
    int next = 257;
    for (int i = 0; i < nsym; i++) {
        if (sym[i].token && sym[i].value < 0) sym[i].value = next++;
        if (!sym[i].token && !sym[i].lhs_used) die(1, "symbol %s is used but is neither a token nor defined by a rule", sym[i].name);
    }
    tok_index = xrealloc(NULL, (size_t)nsym * sizeof *tok_index); tok_sym = xrealloc(NULL, (size_t)nsym * sizeof *tok_sym);
    tok_sym[0] = end; tok_index[end] = 0; ntok = 1;
    for (int i = 0; i < nsym; i++) if (sym[i].token && i != end) tok_index[i] = ntok, tok_sym[ntok++] = i;
    nwords = (ntok + 31) / 32;
    nullable = calloc((size_t)nsym, 1); first = calloc((size_t)nsym, sizeof(Set));
    rules_of = calloc((size_t)nsym, sizeof *rules_of); nrules_of = calloc((size_t)nsym, sizeof *nrules_of);
    for (int i = 0; i < nrule; i++) { int l = rule[i].lhs; rules_of[l] = xrealloc(rules_of[l], (size_t)(nrules_of[l] + 1) * sizeof(int)); rules_of[l][nrules_of[l]++] = i; }
    for (int i = 0; i < nsym; i++) if (sym[i].token) set_add(first[i], tok_index[i]);
    for (int changed = 1; changed;) {
        changed = 0;
        for (int i = 0; i < nrule; i++) {
            int l = rule[i].lhs, k = 0;
            for (; k < rule[i].n; k++) { changed |= set_union(first[l], first[rule[i].rhs[k]]); if (!nullable[rule[i].rhs[k]]) break; }
            if (k == rule[i].n && !nullable[l]) nullable[l] = 1, changed = 1;
        }
    }
    build();
    char name[PATH_MAX];
    snprintf(name, sizeof name, "%s.tab.c", file_prefix);
    code = fopen(name, "w");
    if (!code) die(1, "cannot create %s", name);
    if (dflag) { snprintf(name, sizeof name, "%s.tab.h", file_prefix); header_out = fopen(name, "w"); if (!header_out) die(1, "cannot create %s", name); }
    generate();
    /* trailing user code */
    if (!strncmp(text + pos, "%%", 2)) fputs(text + pos + 2, code);
    if (fclose(code) || (header_out && fclose(header_out))) die(1, "write error");
    return 0;
}
