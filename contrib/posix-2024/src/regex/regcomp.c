/* regcomp - POSIX.1-2024, <regex.h>: parse into a tree, then emit a program. */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "px_regex.h"
#include "program.h"

#define MAX_CODE 60000
#define MAX_DEPTH 200

enum kind { N_EMPTY, N_SET, N_BOL, N_EOL, N_BACKREF, N_GROUP, N_CAT, N_ALT, N_REPEAT };

struct node {
    enum kind kind;
    int value, min, max;            /* set index or group number; repeat bounds */
    struct node *left, *right, *chain;
};

struct parser {
    const char *p;
    int extended, flags, error, depth;
    struct node *all;               /* every node, for release */
    struct px_program *prog;
    int nsets, closed[10];
};

static struct node *make(struct parser *ps, enum kind kind, struct node *l, struct node *r)
{
    struct node *n = calloc(1, sizeof *n);

    if (n == NULL) {
        ps->error = REG_ESPACE;
        return NULL;
    }
    n->kind = kind;
    n->left = l;
    n->right = r;
    n->chain = ps->all;
    ps->all = n;
    return n;
}

static void set_add(unsigned char *set, int c)
{
    set[c >> 3] |= (unsigned char)(1u << (c & 7));
}

static struct node *set_node(struct parser *ps, unsigned char *bits, int negate)
{
    struct px_program *pg = ps->prog;
    unsigned char (*grown)[32];
    struct node *n;

    if (ps->flags & REG_ICASE)
        for (int c = 0; c < 256; c++)
            if (bits[c >> 3] & (1u << (c & 7))) {
                set_add(bits, tolower(c));
                set_add(bits, toupper(c));
            }
    if (negate) {
        for (int i = 0; i < 32; i++)
            bits[i] = (unsigned char)~bits[i];
        if (ps->flags & REG_NEWLINE)
            bits['\n' >> 3] &= (unsigned char)~(1u << ('\n' & 7));
    }
    bits[0] &= (unsigned char)~1u;          /* never match the terminator */
    grown = realloc(pg->sets, (size_t)(ps->nsets + 1) * sizeof *grown);
    n = make(ps, N_SET, NULL, NULL);
    if (grown == NULL || n == NULL) {
        ps->error = REG_ESPACE;
        if (grown != NULL)
            pg->sets = grown;
        return NULL;
    }
    pg->sets = grown;
    memcpy(grown[ps->nsets], bits, 32);
    n->value = ps->nsets++;
    return n;
}

static struct node *literal(struct parser *ps, int c)
{
    unsigned char bits[32] = {0};

    set_add(bits, c);
    return set_node(ps, bits, 0);
}

/* [...] with the text positioned after '['. */
static struct node *bracket(struct parser *ps)
{
    static const struct { const char *name; int (*test)(int); } classes[] = {
        {"alnum", isalnum}, {"alpha", isalpha}, {"blank", isblank}, {"cntrl", iscntrl},
        {"digit", isdigit}, {"graph", isgraph}, {"lower", islower}, {"print", isprint},
        {"punct", ispunct}, {"space", isspace}, {"upper", isupper}, {"xdigit", isxdigit},
    };
    unsigned char bits[32] = {0};
    int negate = *ps->p == '^', first = 1;

    ps->p += negate;
    for (; first || *ps->p != ']'; first = 0) {
        int low, high;

        if (*ps->p == '\0') {
            ps->error = REG_EBRACK;
            return NULL;
        }
        if (ps->p[0] == '[' && (ps->p[1] == ':' || ps->p[1] == '.' || ps->p[1] == '=')) {
            char mark = ps->p[1], close[3] = {mark, ']', 0};
            const char *start = ps->p + 2, *end = strstr(start, close);
            size_t len;

            if (end == NULL) {
                ps->error = REG_EBRACK;
                return NULL;
            }
            len = (size_t)(end - start);
            ps->p = end + 2;
            if (mark == ':') {
                size_t i = 0;

                for (; i < sizeof classes / sizeof *classes; i++)
                    if (strlen(classes[i].name) == len && memcmp(classes[i].name, start, len) == 0)
                        break;
                if (i == sizeof classes / sizeof *classes) {
                    ps->error = REG_ECTYPE;
                    return NULL;
                }
                for (int c = 1; c < 256; c++)
                    if (classes[i].test(c))
                        set_add(bits, c);
                continue;
            }
            if (len != 1) {
                ps->error = REG_ECOLLATE;
                return NULL;
            }
            low = (unsigned char)*start;
        } else {
            low = (unsigned char)*ps->p++;
        }
        high = low;
        if (ps->p[0] == '-' && ps->p[1] != ']' && ps->p[1] != '\0') {
            ps->p++;
            if (ps->p[0] == '[' && ps->p[1] == '.' && ps->p[2] != '\0' && ps->p[3] == '.' && ps->p[4] == ']') {
                high = (unsigned char)ps->p[2];
                ps->p += 5;
            } else {
                high = (unsigned char)*ps->p++;
            }
            if (high < low) {
                ps->error = REG_ERANGE;
                return NULL;
            }
        }
        for (int c = low; c <= high; c++)
            set_add(bits, c);
    }
    ps->p++;
    return set_node(ps, bits, negate);
}

static struct node *alternation(struct parser *ps);

static int at_group_end(const struct parser *ps)
{
    if (ps->extended)
        return *ps->p == ')' && ps->depth > 0;
    return ps->p[0] == '\\' && ps->p[1] == ')';
}

static struct node *group(struct parser *ps)
{
    int number;
    struct node *inner, *n;

    if (++ps->depth > MAX_DEPTH) {
        ps->error = REG_ESPACE;
        return NULL;
    }
    number = ++ps->prog->groups;
    inner = alternation(ps);
    if (ps->error)
        return NULL;
    if (!at_group_end(ps)) {
        ps->error = REG_EPAREN;
        return NULL;
    }
    ps->p += ps->extended ? 1 : 2;
    ps->depth--;
    if (number < 10)
        ps->closed[number] = 1;
    n = make(ps, N_GROUP, inner, NULL);
    if (n != NULL)
        n->value = number;
    return n;
}

static struct node *atom(struct parser *ps, int at_start)
{
    int c = (unsigned char)*ps->p++;
    unsigned char bits[32] = {0};

    if (c == '[')
        return bracket(ps);
    if (c == '.')
        return set_node(ps, bits, 1);
    if (c == '^' && (ps->extended || at_start))
        return make(ps, N_BOL, NULL, NULL);
    if (c == '$' && (ps->extended || *ps->p == '\0' || (ps->p[0] == '\\' && ps->p[1] == ')')))
        return make(ps, N_EOL, NULL, NULL);
    if (ps->extended) {
        if (c == '(')
            return group(ps);
        if (c == '*' || c == '+' || c == '?' || c == '{') {
            ps->error = REG_BADRPT;
            return NULL;
        }
    }
    if (c == '\\') {
        c = (unsigned char)*ps->p++;
        if (c == '\0') {
            ps->error = REG_EESCAPE;
            return NULL;
        }
        if (!ps->extended && c == '(')
            return group(ps);
        if (!ps->extended && c == ')') {
            ps->error = REG_EPAREN;
            return NULL;
        }
        if (c >= '1' && c <= '9') {
            struct node *n;

            if (!ps->closed[c - '0']) {
                ps->error = REG_ESUBREG;
                return NULL;
            }
            n = make(ps, N_BACKREF, NULL, NULL);
            if (n != NULL)
                n->value = c - '0';
            ps->prog->has_backref = 1;
            return n;
        }
    }
    return literal(ps, c);
}

/* Reads "m", "m," or "m,n" followed by the closing brace. */
static int bounds(struct parser *ps, int *min, int *max)
{
    char *end;
    long a, b;

    if (!isdigit((unsigned char)*ps->p))
        return ps->error = REG_BADBR;
    a = strtol(ps->p, &end, 10);
    b = a;
    ps->p = end;
    if (*ps->p == ',') {
        ps->p++;
        if (isdigit((unsigned char)*ps->p)) {
            b = strtol(ps->p, &end, 10);
            ps->p = end;
        } else {
            b = -1;
        }
    }
    if (!ps->extended && *ps->p == '\\')
        ps->p++;
    else if (!ps->extended)
        return ps->error = REG_EBRACE;
    if (*ps->p != '}')
        return ps->error = *ps->p ? REG_BADBR : REG_EBRACE;
    ps->p++;
    if (a > 255 || b > 255 || (b >= 0 && b < a))
        return ps->error = REG_BADBR;
    *min = (int)a;
    *max = (int)b;
    return 0;
}

static struct node *repetition(struct parser *ps, struct node *n)
{
    int stacked = 0;

    for (;;) {
        int min = 0, max = -1;
        struct node *r;

        if (*ps->p == '*') {
            ps->p++;
        } else if (ps->extended && *ps->p == '+') {
            ps->p++;
            min = 1;
        } else if (ps->extended && *ps->p == '?') {
            ps->p++;
            max = 1;
        } else if (ps->extended && *ps->p == '{') {
            ps->p++;
            if (bounds(ps, &min, &max))
                return NULL;
        } else if (!ps->extended && ps->p[0] == '\\' && ps->p[1] == '{') {
            ps->p += 2;
            if (bounds(ps, &min, &max))
                return NULL;
        } else {
            return n;
        }
        if (++stacked > 8) {
            ps->error = REG_ESPACE;
            return NULL;
        }
        r = make(ps, N_REPEAT, n, NULL);
        if (r == NULL)
            return NULL;
        r->min = min;
        r->max = max;
        n = r;
    }
}

/* A concatenation, kept as a right-leaning list. */
static struct node *branch(struct parser *ps)
{
    struct node *head = NULL, **tail = &head;
    int first = 1;

    while (!ps->error && *ps->p != '\0' && !(ps->extended && *ps->p == '|') && !at_group_end(ps)) {
        struct node *n, *cat;

        if (!ps->extended && first && *ps->p == '*') {
            ps->p++;
            n = literal(ps, '*');
        } else {
            n = atom(ps, first);
        }
        if (n == NULL)
            return NULL;
        /* after a leading BRE anchor, '*' is still an ordinary character */
        first = !ps->extended && first && n->kind == N_BOL;
        if (n->kind != N_BOL || ps->extended)
            n = repetition(ps, n);
        if (n == NULL || (cat = make(ps, N_CAT, n, NULL)) == NULL)
            return NULL;
        *tail = cat;
        tail = &cat->right;
    }
    return head != NULL ? head : make(ps, N_EMPTY, NULL, NULL);
}

static struct node *alternation(struct parser *ps)
{
    struct node *n = branch(ps);

    while (!ps->error && ps->extended && *ps->p == '|') {
        ps->p++;
        n = make(ps, N_ALT, n, branch(ps));
    }
    return n;
}

static int emit(struct px_program *pg, enum px_op op, int x, int y)
{
    int at = pg->length;

    if (at >= MAX_CODE)
        return -1;
    pg->code[at] = (struct px_inst){op, x, y};
    pg->length++;
    return at;
}

/* Appends the code for n; returns non-zero when the program grows too large. */
static int generate(struct px_program *pg, const struct node *n)
{
    int split, jmp, start;

    for (; n != NULL && n->kind == N_CAT; n = n->right)
        if (generate(pg, n->left))
            return 1;
    if (n == NULL || n->kind == N_EMPTY)
        return 0;
    switch (n->kind) {
    case N_SET:
        return emit(pg, RX_SET, n->value, 0) < 0;
    case N_BOL:
        return emit(pg, RX_BOL, 0, 0) < 0;
    case N_EOL:
        return emit(pg, RX_EOL, 0, 0) < 0;
    case N_BACKREF:
        return emit(pg, RX_BACKREF, n->value, 0) < 0;
    case N_GROUP:
        return emit(pg, RX_SAVE, 2 * n->value, 0) < 0 || generate(pg, n->left)
            || emit(pg, RX_SAVE, 2 * n->value + 1, 0) < 0;
    case N_ALT:
        if ((split = emit(pg, RX_SPLIT, 0, 0)) < 0 || generate(pg, n->left)
            || (jmp = emit(pg, RX_JMP, 0, 0)) < 0)
            return 1;
        pg->code[split].x = split + 1;
        pg->code[split].y = pg->length;
        if (generate(pg, n->right))
            return 1;
        pg->code[jmp].x = pg->length;
        return 0;
    case N_REPEAT:
        for (int i = 0; i < n->min; i++)
            if (generate(pg, n->left))
                return 1;
        if (n->max < 0) {
            if ((split = emit(pg, RX_SPLIT, 0, 0)) < 0 || generate(pg, n->left)
                || emit(pg, RX_JMP, split, 0) < 0)
                return 1;
            pg->code[split].x = split + 1;
            pg->code[split].y = pg->length;
            return 0;
        }
        start = -1;             /* chain of exits to patch */
        for (int i = n->min; i < n->max; i++) {
            if ((split = emit(pg, RX_SPLIT, 0, start)) < 0 || generate(pg, n->left))
                return 1;
            pg->code[split].x = split + 1;
            start = split;
        }
        while (start >= 0) {
            int next = pg->code[start].y;

            pg->code[start].y = pg->length;
            start = next;
        }
        return 0;
    default:
        return 0;
    }
}

int px_regcomp(px_regex_t *restrict preg, const char *restrict pattern, int cflags)
{
    struct parser ps = {.p = pattern, .extended = (cflags & REG_EXTENDED) != 0, .flags = cflags};
    struct node *tree;

    preg->re_program = NULL;
    preg->re_nsub = 0;
    ps.prog = calloc(1, sizeof *ps.prog);
    if (ps.prog == NULL)
        return REG_ESPACE;
    ps.prog->flags = cflags;
    tree = alternation(&ps);
    if (!ps.error && *ps.p != '\0')
        ps.error = REG_EPAREN;
    if (!ps.error) {
        ps.prog->code = malloc(MAX_CODE * sizeof *ps.prog->code);
        if (ps.prog->code == NULL || emit(ps.prog, RX_SAVE, 0, 0) < 0 || generate(ps.prog, tree)
            || emit(ps.prog, RX_SAVE, 1, 0) < 0 || emit(ps.prog, RX_MATCH, 0, 0) < 0)
            ps.error = REG_ESPACE;
    }
    while (ps.all != NULL) {
        struct node *next = ps.all->chain;

        free(ps.all);
        ps.all = next;
    }
    if (ps.error) {
        free(ps.prog->code);
        free(ps.prog->sets);
        free(ps.prog);
        return ps.error;
    }
    struct px_inst *shrunk = realloc(ps.prog->code, (size_t)ps.prog->length * sizeof *shrunk);
    if (shrunk != NULL)
        ps.prog->code = shrunk;
    preg->re_nsub = (size_t)ps.prog->groups;
    preg->re_program = ps.prog;
    return 0;
}
