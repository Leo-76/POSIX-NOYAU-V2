/* patch: apply context, unified or normal diffs. */
#include "common.h"
typedef struct { char **v; int n, cap; int no_newline; } Lines;
static void push(Lines *l, char *s) { if (l->n == l->cap) l->v = xrealloc(l->v, (size_t)(l->cap = l->cap * 2 + 64) * sizeof *l->v); l->v[l->n++] = s; }
static int reverse, forward, blanks, strip = -1, backup;
static const char *outfile, *rejfile, *ifdef_name;
static Lines patch; static int pp;               /* patch text and read position */
typedef struct { int old_start, new_start; Lines old, new_; char *oc, *nc; } Hunk;   /* oc/nc: ' ' context, '-' or '+' change */
static int starts(const char *s, const char *p) { return !strncmp(s, p, strlen(p)); }
static void hadd(Lines *l, char **kinds, const char *text, char kind) {
    push(l, xstrdup(text));
    *kinds = xrealloc(*kinds, (size_t)l->n + 1);
    (*kinds)[l->n - 1] = kind;
}
static char *header_name(const char *s) {
    const char *e = strchr(s, '\t');
    if (!e) e = s + strlen(s);
    char *n = strndup(s, (size_t)(e - s));
    if (!strcmp(n, "/dev/null")) return n;
    char *p = n;
    if (strip < 0) { char *slash = strrchr(n, '/'); if (slash) p = slash + 1; }
    else for (int k = 0; k < strip; k++) { char *slash = strchr(p, '/'); if (!slash) break; while (*slash == '/') slash++; p = slash; }
    return xstrdup(p);
}
/* mark an "at end of file without newline" note */
static void note(int which_old, int which_new, Hunk *h) {
    if (pp < patch.n && patch.v[pp][0] == '\\') { if (which_old) h->old.no_newline = 1; if (which_new) h->new_.no_newline = 1; pp++; }
}
static int parse_unified(Hunk *h) {
    int a, al = 1, b, bl = 1;
    const char *s = patch.v[pp];
    if (sscanf(s, "@@ -%d,%d +%d,%d", &a, &al, &b, &bl) != 4) {
        al = 1;
        if (sscanf(s, "@@ -%d +%d,%d", &a, &b, &bl) != 3) { bl = 1; if (sscanf(s, "@@ -%d,%d +%d", &a, &al, &b) != 3) { al = 1; if (sscanf(s, "@@ -%d +%d", &a, &b) != 2) return 0; } }
    }
    pp++;
    memset(h, 0, sizeof *h);
    h->old_start = al ? a : a + 1; h->new_start = bl ? b : b + 1;
    while ((al > 0 || bl > 0) && pp < patch.n) {
        const char *l = patch.v[pp++];
        char k = *l ? *l : ' ';
        const char *t = *l ? l + 1 : "";
        if (k == ' ') { hadd(&h->old, &h->oc, t, ' '); hadd(&h->new_, &h->nc, t, ' '); al--; bl--; note(1, 1, h); }
        else if (k == '-') { hadd(&h->old, &h->oc, t, '-'); al--; note(1, 0, h); }
        else if (k == '+') { hadd(&h->new_, &h->nc, t, '+'); bl--; note(0, 1, h); }
        else die(2, "malformed patch at line %d", pp);
    }
    return 1;
}
static int range_of(const char *s, int *a, int *b) { if (sscanf(s, "%d,%d", a, b) == 2) return 1; if (sscanf(s, "%d", a) == 1) { *b = *a; return 1; } return 0; }
static void context_side(Lines *l, char **kinds, int count, Hunk *h, int old) {
    for (int i = 0; i < count && pp < patch.n; i++) {
        const char *s = patch.v[pp];
        if (!((s[0] == ' ' || s[0] == '-' || s[0] == '+' || s[0] == '!') && s[1] == ' ')) break;
        pp++;
        hadd(l, kinds, s + 2, s[0] == ' ' ? ' ' : old ? '-' : '+');
        note(old, !old, h);
    }
}
static int parse_context(Hunk *h) {
    pp++;                                        /* *************** */
    int a, b, c, d;
    if (pp >= patch.n || !starts(patch.v[pp], "*** ") || !range_of(patch.v[pp] + 4, &a, &b)) return 0;
    pp++;
    memset(h, 0, sizeof *h);
    if (pp < patch.n && !starts(patch.v[pp], "--- ")) context_side(&h->old, &h->oc, b - a + 1, h, 1);
    if (pp >= patch.n || !range_of(patch.v[pp] + 4, &c, &d)) return 0;
    pp++;
    context_side(&h->new_, &h->nc, d - c + 1, h, 0);
    /* an omitted side consists of the context lines of the other */
    if (!h->old.n) for (int i = 0; i < h->new_.n; i++) if (h->nc[i] == ' ') hadd(&h->old, &h->oc, h->new_.v[i], ' ');
    if (!h->new_.n) for (int i = 0; i < h->old.n; i++) if (h->oc[i] == ' ') hadd(&h->new_, &h->nc, h->old.v[i], ' ');
    h->old_start = h->old.n ? a : a + 1; h->new_start = h->new_.n ? c : c + 1;
    return 1;
}
static int is_normal(const char *s) {
    if (!isdigit((unsigned char)*s)) return 0;
    while (isdigit((unsigned char)*s) || *s == ',') s++;
    if (!*s || !strchr("acd", *s)) return 0;
    s++;
    if (!isdigit((unsigned char)*s)) return 0;
    while (isdigit((unsigned char)*s) || *s == ',') s++;
    return !*s;
}
static int parse_normal(Hunk *h) {
    const char *s = patch.v[pp++];
    int a, b, c, d;
    size_t k = strcspn(s, "acd");
    char op = s[k];
    range_of(s, &a, &b); range_of(s + k + 1, &c, &d);
    memset(h, 0, sizeof *h);
    if (op != 'a') while (pp < patch.n && starts(patch.v[pp], "< ")) { hadd(&h->old, &h->oc, patch.v[pp++] + 2, '-'); note(1, 0, h); }
    if (op == 'c' && pp < patch.n && !strcmp(patch.v[pp], "---")) pp++;
    if (op != 'd') while (pp < patch.n && starts(patch.v[pp], "> ")) { hadd(&h->new_, &h->nc, patch.v[pp++] + 2, '+'); note(0, 1, h); }
    h->old_start = op == 'a' ? a + 1 : a; h->new_start = op == 'd' ? c + 1 : c;
    return 1;
}
static void swap_hunk(Hunk *h) {
    Lines t = h->old; h->old = h->new_; h->new_ = t;
    char *k = h->oc; h->oc = h->nc; h->nc = k;
    for (int i = 0; i < h->old.n; i++) if (h->oc[i] == '+') h->oc[i] = '-';
    for (int i = 0; i < h->new_.n; i++) if (h->nc[i] == '-') h->nc[i] = '+';
    int s = h->old_start; h->old_start = h->new_start; h->new_start = s;
}
static int line_equal(const char *a, const char *b) {
    if (!blanks) return !strcmp(a, b);
    for (;;) {
        if ((*a == ' ' || *a == '\t') && (*b == ' ' || *b == '\t')) { while (*a == ' ' || *a == '\t') a++; while (*b == ' ' || *b == '\t') b++; continue; }
        if (*a != *b) return 0;
        if (!*a) return 1;
        a++, b++;
    }
}
/* does the pattern match the file at pos, ignoring `fuzz` context lines at each end? */
static int fits(const Lines *file, int pos, const Lines *want, const char *kinds, int fuzz) {
    int lead = 0, tail = 0;
    while (lead < fuzz && lead < want->n && kinds[lead] == ' ') lead++;
    while (tail < fuzz && tail < want->n - lead && kinds[want->n - 1 - tail] == ' ') tail++;
    if (pos < 0 || pos + want->n > file->n) return 0;
    for (int i = lead; i < want->n - tail; i++) if (!line_equal(file->v[pos + i], want->v[i])) return 0;
    return 1;
}
static int locate(const Lines *file, const Hunk *h, int guess, int *fuzz_used) {
    for (int fuzz = 0; fuzz <= 2; fuzz++)
        for (int d = 0; d <= file->n + 1; d++)
            for (int sign = 1; sign >= -1; sign -= 2) {
                if (!d && sign < 0) continue;
                if (fits(file, guess + sign * d, &h->old, h->oc, fuzz)) { *fuzz_used = fuzz; return guess + sign * d; }
            }
    return -1;
}
static void write_reject(const char *name, const Hunk *h) {
    char path[PATH_MAX];
    if (rejfile) snprintf(path, sizeof path, "%s", rejfile); else snprintf(path, sizeof path, "%s.rej", name);
    static int opened;
    FILE *f = fopen(path, opened++ ? "a" : "w");
    if (!f) { warn(path); return; }
    fprintf(f, "***************\n*** %d,%d ****\n", h->old_start, h->old_start + h->old.n - 1);
    for (int i = 0; i < h->old.n; i++) fprintf(f, "%c %s\n", h->oc[i], h->old.v[i]);
    fprintf(f, "--- %d,%d ----\n", h->new_start, h->new_start + h->new_.n - 1);
    for (int i = 0; i < h->new_.n; i++) fprintf(f, "%c %s\n", h->nc[i], h->new_.v[i]);
    fclose(f);
}
static void read_lines(FILE *f, Lines *l) {
    char *line = NULL; size_t cap = 0; ssize_t n;
    while ((n = getline(&line, &cap, f)) >= 0) {
        if (n && line[n - 1] == '\n') line[--n] = 0; else l->no_newline = 1;
        push(l, xstrdup(line));
    }
    free(line);
}
static int rejected;
static void apply(const char *name, Hunk *hunks, int nh, int create, int delete_) {
    Lines file = {0};
    FILE *f = fopen(name, "r");
    if (f) read_lines(f, &file), fclose(f);
    else if (!create) die(2, "cannot open %s", name);
    Lines out = {0};
    int done = 0, delta = 0, failed = 0, no_newline = file.no_newline, total_rej = 0;
    printf("patching file %s\n", name);
    for (int i = 0; i < nh; i++) {
        Hunk *h = &hunks[i];
        if (reverse) swap_hunk(h);
        int guess = h->old_start - 1 + delta, fuzz = 0;
        int pos = locate(&file, h, guess, &fuzz);
        if (pos >= 0 && !h->old.n) pos = guess < 0 ? 0 : guess > file.n ? file.n : guess;
        if (pos < done) pos = -1;
        if (pos < 0 && i == 0) {                  /* already applied? */
            Hunk r = *h; swap_hunk(&r);
            int u;
            if (locate(&file, &r, r.old_start - 1, &u) >= 0 && r.old.n) {
                swap_hunk(&r);
                if (forward) { fprintf(stderr, "patch: skipping patch already applied to %s\n", name); return; }
                fprintf(stderr, "patch: reversed or previously applied patch detected\n");
            }
        }
        if (pos < 0) { fprintf(stderr, "Hunk #%d FAILED at %d.\n", i + 1, h->old_start); write_reject(name, h); rejected = 1; total_rej++; failed = 1; continue; }
        if (pos != guess) printf("Hunk #%d succeeded at %d (offset %d lines).\n", i + 1, pos + 1, pos - (h->old_start - 1));
        delta = pos - (h->old_start - 1);          /* hunk positions refer to the original file */
        while (done < pos) push(&out, file.v[done++]);
        /* walk the two sides together, keeping the file's own context lines */
        int o = 0, n = 0, state = 0;
        while (o < h->old.n || n < h->new_.n) {
            int del = o < h->old.n && h->oc[o] == '-', ins = n < h->new_.n && h->nc[n] == '+';
            if (del) {
                if (ifdef_name && state != 1) { char b[512]; snprintf(b, sizeof b, "#ifndef %s", ifdef_name); push(&out, xstrdup(b)); state = 1; }
                if (ifdef_name) push(&out, file.v[done]);
                done++; o++;
            } else if (ins) {
                if (ifdef_name && state != 2) { char b[512]; snprintf(b, sizeof b, state == 1 ? "#else" : "#ifdef %s", ifdef_name); push(&out, xstrdup(b)); state = 2; }
                push(&out, h->new_.v[n++]);
            } else {
                if (state) { push(&out, "#endif"); state = 0; }
                if (o < h->old.n && done < file.n) push(&out, file.v[done++]);
                o++; n++;
            }
        }
        if (state) push(&out, "#endif");
        if (done == file.n) no_newline = h->new_.no_newline;
    }
    while (done < file.n) push(&out, file.v[done++]);
    const char *target = outfile ? outfile : name;
    if (backup && !outfile && !access(name, F_OK)) {
        char orig[PATH_MAX]; snprintf(orig, sizeof orig, "%s.orig", name);
        FILE *b = fopen(orig, "w");
        if (b) { for (int i = 0; i < file.n; i++) fprintf(b, "%s%s", file.v[i], i + 1 < file.n || !file.no_newline ? "\n" : ""); fclose(b); }
    }
    if (delete_ && !out.n && !failed && !outfile) { if (unlink(name)) warn(name); return; }
    FILE *w = fopen(target, "w");
    if (!w) die(2, "cannot write %s", target);
    for (int i = 0; i < out.n; i++) fprintf(w, "%s%s", out.v[i], i + 1 < out.n || !no_newline ? "\n" : "");
    if (fclose(w)) die(2, "write error on %s", target);
    if (total_rej) fprintf(stderr, "%d out of %d hunks FAILED\n", total_rej, nh);
}
int main(int argc, char **argv) {
    prog = "patch";
    int c, kind = 0;
    const char *infile = NULL, *dir = NULL;
    while ((c = getopt(argc, argv, "bcd:D:ei:lnNo:p:r:Ru")) != -1) {
        switch (c) {
        case 'b': backup = 1; break; case 'c': kind = 'c'; break; case 'd': dir = optarg; break; case 'D': ifdef_name = optarg; break;
        case 'e': die(2, "ed scripts are not supported; use ed"); case 'i': infile = optarg; break; case 'l': blanks = 1; break; case 'n': kind = 'n'; break;
        case 'N': forward = 1; break; case 'o': outfile = optarg; break; case 'p': strip = atoi(optarg); break; case 'r': rejfile = optarg; break;
        case 'R': reverse = 1; break; case 'u': kind = 'u'; break; default: return 2;
        }
    }
    if (!infile && optind + 1 < argc) infile = argv[optind + 1];     /* patch file patchfile */
    FILE *f = infile ? NULL : stdin;
    if (dir && chdir(dir)) die(2, "%s: %s", dir, strerror(errno));
    if (infile) f = fopen(infile, "r");
    if (!f) die(2, "%s: %s", infile, strerror(errno));
    read_lines(f, &patch);
    const char *named = optind < argc ? argv[optind] : NULL;
    char *old_name = NULL, *new_name = NULL, *index_name = NULL;
    Hunk *hunks = NULL; int nh = 0, cap = 0, applied = 0;
    char *current = NULL; int create = 0, del = 0;
    for (;;) {
        const char *s = pp < patch.n ? patch.v[pp] : NULL;
        int uni = s && (!kind || kind == 'u') && starts(s, "@@ -"), ctx = s && (!kind || kind == 'c') && starts(s, "***************"), nor = s && (!kind || kind == 'n') && is_normal(s);
        int header = s && !uni && !ctx && !nor && (starts(s, "--- ") || starts(s, "*** ") || starts(s, "Index: ") || starts(s, "diff "));
        if ((!s || header) && nh) { apply(current, hunks, nh, create, del); applied++; nh = 0; old_name = new_name = index_name = NULL; }
        if (!s) break;
        if (header) {
            if (starts(s, "Index: ")) index_name = header_name(s + 7);
            else if (starts(s, "*** ") && pp + 1 < patch.n && starts(patch.v[pp + 1], "--- ")) { old_name = header_name(s + 4); new_name = header_name(patch.v[pp + 1] + 4); pp++; }
            else if (starts(s, "--- ") && pp + 1 < patch.n && starts(patch.v[pp + 1], "+++ ")) { old_name = header_name(s + 4); new_name = header_name(patch.v[pp + 1] + 4); pp++; }
            pp++;
            continue;
        }
        if (!uni && !ctx && !nor) { pp++; continue; }
        if (!nh) {
            const char *from = reverse ? new_name : old_name, *to = reverse ? old_name : new_name;
            create = from && !strcmp(from, "/dev/null"); del = to && !strcmp(to, "/dev/null");
            if (named) current = (char *)named;
            else if (from && strcmp(from, "/dev/null") && !access(from, F_OK)) current = (char *)from;
            else if (to && strcmp(to, "/dev/null") && !access(to, F_OK)) current = (char *)to;
            else if (index_name && !access(index_name, F_OK)) current = index_name;
            else if (create) current = (char *)to;
            else die(2, "cannot determine the file to patch");
        }
        if (nh == cap) hunks = xrealloc(hunks, (size_t)(cap = cap * 2 + 16) * sizeof *hunks);
        if (!(uni ? parse_unified(&hunks[nh]) : ctx ? parse_context(&hunks[nh]) : parse_normal(&hunks[nh]))) die(2, "malformed patch at line %d", pp);
        nh++;
    }
    if (!applied) die(2, "only garbage was found in the patch input");
    finish();
    return rejected;
}
