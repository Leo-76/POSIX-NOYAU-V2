/* regexec - POSIX.1-2024, <regex.h>.
 * Without back-references the program runs as a parallel (Pike) machine, in time
 * proportional to the input; with them it backtracks, within a step budget.
 * The whole match is leftmost-longest. Subexpressions follow greedy priority,
 * which can differ from the POSIX rule on ambiguous patterns. */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "px_regex.h"
#include "program.h"

struct run {
    const struct px_program *pg;
    const char *s;
    size_t len;
    int eflags, nslots;
    regoff_t *best;
    int found;
    long budget;
    int *last;              /* backtracker: position of the last visit to each split */
};

static int at_bol(const struct run *r, size_t i)
{
    if (i == 0 && !(r->eflags & REG_NOTBOL))
        return 1;
    return (r->pg->flags & REG_NEWLINE) && i > 0 && r->s[i - 1] == '\n';
}

static int at_eol(const struct run *r, size_t i)
{
    if (i == r->len && !(r->eflags & REG_NOTEOL))
        return 1;
    return (r->pg->flags & REG_NEWLINE) && i < r->len && r->s[i] == '\n';
}

static int in_set(const struct px_program *pg, int set, unsigned char c)
{
    return pg->sets[set][c >> 3] & (1u << (c & 7));
}

/* Keeps the match with the smallest start, then the largest end. */
static void record(struct run *r, const regoff_t *slots)
{
    if (!r->found || slots[0] < r->best[0] || (slots[0] == r->best[0] && slots[1] > r->best[1])) {
        memcpy(r->best, slots, (size_t)r->nslots * sizeof *slots);
        r->found = 1;
    }
}

/* ---- parallel simulation ---- */

struct list {
    int *pc, n;
    regoff_t *slots;        /* nslots values per thread */
};

struct frame {
    int pc, slot;           /* slot >= 0: restore that capture to `old` */
    regoff_t old;
};

/* Follows the empty transitions from pc and appends the waiting threads. */
static void add_thread(struct run *r, struct list *l, unsigned *mark, unsigned gen,
                       struct frame *stack, int pc, size_t i, regoff_t *slots)
{
    int top = 0;

    stack[top++] = (struct frame){pc, -1, 0};
    while (top > 0) {
        struct frame f = stack[--top];

        if (f.slot >= 0) {
            slots[f.slot] = f.old;
            continue;
        }
        if (mark[f.pc] == gen)
            continue;
        mark[f.pc] = gen;
        const struct px_inst *in = &r->pg->code[f.pc];

        switch (in->op) {
        case RX_JMP:
            stack[top++] = (struct frame){in->x, -1, 0};
            break;
        case RX_SPLIT:
            stack[top++] = (struct frame){in->y, -1, 0};
            stack[top++] = (struct frame){in->x, -1, 0};
            break;
        case RX_SAVE:
            stack[top++] = (struct frame){0, in->x, slots[in->x]};
            slots[in->x] = (regoff_t)i;
            stack[top++] = (struct frame){f.pc + 1, -1, 0};
            break;
        case RX_BOL:
            if (at_bol(r, i))
                stack[top++] = (struct frame){f.pc + 1, -1, 0};
            break;
        case RX_EOL:
            if (at_eol(r, i))
                stack[top++] = (struct frame){f.pc + 1, -1, 0};
            break;
        default:
            l->pc[l->n] = f.pc;
            memcpy(l->slots + (size_t)l->n * (size_t)r->nslots, slots, (size_t)r->nslots * sizeof *slots);
            l->n++;
        }
    }
}

static int parallel(struct run *r)
{
    int n = r->pg->length, result = REG_ESPACE;
    size_t slot_bytes = (size_t)n * (size_t)r->nslots * sizeof(regoff_t);
    struct list a = {malloc((size_t)n * sizeof(int)), 0, malloc(slot_bytes)};
    struct list b = {malloc((size_t)n * sizeof(int)), 0, malloc(slot_bytes)};
    struct list *now = &a, *next = &b;
    unsigned *mark = calloc((size_t)n, sizeof *mark), gen = 1;
    struct frame *stack = malloc((size_t)(2 * n + 2) * sizeof *stack);
    regoff_t *slots = malloc((size_t)r->nslots * sizeof *slots);

    if (!a.pc || !a.slots || !b.pc || !b.slots || !mark || !stack || !slots)
        goto out;
    for (size_t i = 0;; i++) {
        if (!r->found) {                /* a new attempt, with the lowest priority */
            for (int k = 0; k < r->nslots; k++)
                slots[k] = -1;
            add_thread(r, now, mark, gen, stack, 0, i, slots);
        }
        gen++;
        next->n = 0;
        for (int t = 0; t < now->n; t++) {
            const struct px_inst *in = &r->pg->code[now->pc[t]];
            regoff_t *mine = now->slots + (size_t)t * (size_t)r->nslots;

            if (in->op == RX_MATCH)
                record(r, mine);
            else if (i < r->len && in_set(r->pg, in->x, (unsigned char)r->s[i]))
                add_thread(r, next, mark, gen, stack, now->pc[t] + 1, i + 1, mine);
        }
        if (i >= r->len || (r->found && next->n == 0))
            break;
        struct list *swap = now;
        now = next;
        next = swap;
    }
    result = r->found ? 0 : REG_NOMATCH;
out:
    free(a.pc);
    free(a.slots);
    free(b.pc);
    free(b.slots);
    free(mark);
    free(stack);
    free(slots);
    return result;
}

/* ---- backtracking, for back-references ---- */

/* Explores every path; returns non-zero if the budget runs out. */
static int explore(struct run *r, int pc, size_t i, regoff_t *slots, int depth)
{
    for (;;) {
        const struct px_inst *in = &r->pg->code[pc];

        if (--r->budget < 0 || depth > 20000)
            return 1;
        switch (in->op) {
        case RX_MATCH:
            record(r, slots);
            return 0;
        case RX_SET:
            if (i >= r->len || !in_set(r->pg, in->x, (unsigned char)r->s[i]))
                return 0;
            i++;
            pc++;
            break;
        case RX_BOL:
            if (!at_bol(r, i))
                return 0;
            pc++;
            break;
        case RX_EOL:
            if (!at_eol(r, i))
                return 0;
            pc++;
            break;
        case RX_JMP:
            pc = in->x;
            break;
        case RX_SPLIT: {
            int before = r->last[pc], failed;

            if (before == (int)i)       /* the loop body matched nothing */
                return 0;
            r->last[pc] = (int)i;
            failed = explore(r, in->x, i, slots, depth + 1);
            if (!failed)
                failed = explore(r, in->y, i, slots, depth + 1);
            r->last[pc] = before;
            return failed;
        }
        case RX_SAVE: {
            regoff_t old = slots[in->x];
            int failed;

            slots[in->x] = (regoff_t)i;
            failed = explore(r, pc + 1, i, slots, depth + 1);
            slots[in->x] = old;
            return failed;
        }
        case RX_BACKREF: {
            regoff_t from = slots[2 * in->x], to = slots[2 * in->x + 1];
            size_t n;

            if (from < 0 || to < from)
                return 0;
            n = (size_t)(to - from);
            if (n > r->len - i)
                return 0;
            for (size_t k = 0; k < n; k++) {
                unsigned char x = (unsigned char)r->s[(size_t)from + k], y = (unsigned char)r->s[i + k];

                if (x != y && (!(r->pg->flags & REG_ICASE) || tolower(x) != tolower(y)))
                    return 0;
            }
            i += n;
            pc++;
            break;
        }
        }
    }
}

static int backtrack(struct run *r)
{
    regoff_t *slots = malloc((size_t)r->nslots * sizeof *slots);
    int result = REG_NOMATCH;

    r->last = malloc((size_t)r->pg->length * sizeof *r->last);
    if (slots == NULL || r->last == NULL) {
        result = REG_ESPACE;
    } else {
        r->budget = 5000000;
        for (size_t start = 0; start <= r->len && !r->found; start++) {
            for (int k = 0; k < r->nslots; k++)
                slots[k] = -1;
            for (int k = 0; k < r->pg->length; k++)
                r->last[k] = -1;
            if (explore(r, 0, start, slots, 0)) {
                result = REG_ESPACE;
                break;
            }
        }
        if (r->found)
            result = 0;
    }
    free(slots);
    free(r->last);
    return result;
}

int px_regexec(const px_regex_t *restrict preg, const char *restrict string, size_t nmatch,
               regmatch_t pmatch[restrict], int eflags)
{
    const struct px_program *pg = preg->re_program;
    struct run r = {.pg = pg, .s = string, .len = strlen(string), .eflags = eflags,
                    .nslots = 2 * (pg->groups + 1)};
    int result;

    r.best = malloc((size_t)r.nslots * sizeof *r.best);
    if (r.best == NULL)
        return REG_ESPACE;
    result = pg->has_backref ? backtrack(&r) : parallel(&r);
    if (result == 0 && !(pg->flags & REG_NOSUB))
        for (size_t i = 0; i < nmatch; i++) {
            int set = i <= (size_t)pg->groups && r.best[2 * i] >= 0 && r.best[2 * i + 1] >= 0;

            pmatch[i].rm_so = set ? r.best[2 * i] : -1;
            pmatch[i].rm_eo = set ? r.best[2 * i + 1] : -1;
        }
    free(r.best);
    return result;
}
