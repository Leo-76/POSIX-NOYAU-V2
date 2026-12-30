#include "common.h"
struct line { char *text, **f; int n; };
static int sep = -1;
static char *empty = "";
static int read_line(FILE *fp, struct line *l) {
    size_t cap = 0; char *s = NULL;
    free(l->text); free(l->f); l->text = NULL; l->f = NULL; l->n = 0;
    ssize_t r = getline(&s, &cap, fp);
    if (r <= 0) { free(s); return 0; }
    s[strcspn(s, "\n")] = 0;
    l->text = s;
    for (char *p = s;;) {
        if (sep < 0) { while (isblank((unsigned char)*p)) p++; if (!*p) break; }
        l->f = xrealloc(l->f, (size_t)(l->n + 1) * sizeof *l->f);
        l->f[l->n++] = p;
        while (*p && (sep < 0 ? !isblank((unsigned char)*p) : (unsigned char)*p != sep)) p++;
        if (!*p) break;
        *p++ = 0;
    }
    return 1;
}
static const char *fld(const struct line *l, int i) { return l && i < l->n ? l->f[i] : empty; }
static struct { int file, field; } *outl; static int nout;
static const char *fill;
static int jf[2];
static int first;
static void out(const char *s) {
    if (!first) putchar(sep < 0 ? ' ' : sep);
    first = 0;
    fputs(*s ? s : fill ? fill : "", stdout);
}
static void emit(const struct line *a, const struct line *b) {
    const struct line *l[2] = {a, b};
    first = 1;
    if (nout) {
        for (int i = 0; i < nout; i++)
            if (!outl[i].file) out(a ? fld(a, jf[0]) : fld(b, jf[1]));
            else out(fld(l[outl[i].file - 1], outl[i].field));
    } else {
        out(a ? fld(a, jf[0]) : fld(b, jf[1]));
        for (int k = 0; k < 2; k++) if (l[k]) for (int i = 0; i < l[k]->n; i++) if (i != jf[k]) out(l[k]->f[i]);
    }
    putchar('\n');
}
int main(int argc, char **argv) {
    prog = "join";
    setlocale(LC_COLLATE, "");
    int unpaired[2] = {0}, only = 0, c;
    while ((c = getopt(argc, argv, "a:v:1:2:e:o:t:")) != -1) {
        if (c == 'a' || c == 'v') { long k = number(optarg, "file number"); if (k < 1 || k > 2) die(1, "bad file number"); unpaired[k - 1] = 1; if (c == 'v') only = 1; }
        else if (c == '1' || c == '2') jf[c - '1'] = (int)number(optarg, "field") - 1;
        else if (c == 'e') fill = optarg;
        else if (c == 't') sep = (unsigned char)*optarg;
        else if (c == 'o') {
            for (char *t = strtok(optarg, ", "); t; t = strtok(NULL, ", ")) {
                outl = xrealloc(outl, (size_t)(nout + 1) * sizeof *outl);
                if (!strcmp(t, "0")) outl[nout].file = 0, outl[nout].field = 0;
                else if ((t[0] == '1' || t[0] == '2') && t[1] == '.') outl[nout].file = t[0] - '0', outl[nout].field = (int)number(t + 2, "field") - 1;
                else die(1, "bad output list");
                nout++;
            }
        } else return 1;
    }
    NEXT(argv, argc);
    if (argc != 2) die(1, "usage: join [options] file1 file2");
    FILE *f1 = input(argv[0]), *f2 = input(argv[1]);
    if (!f1 || !f2) return 1;
    struct line a = {0}, b = {0}, *group = NULL; int ng = 0, gcap = 0;
    int ha = read_line(f1, &a), hb = read_line(f2, &b);
    while (ha || hb) {
        int d = !ha ? 1 : !hb ? -1 : strcoll(fld(&a, jf[0]), fld(&b, jf[1]));
        if (d < 0) { if (unpaired[0]) emit(&a, NULL); ha = read_line(f1, &a); }
        else if (d > 0) { if (unpaired[1]) emit(NULL, &b); hb = read_line(f2, &b); }
        else {
            ng = 0;                             /* collect all lines of file 2 with this key */
            char *key = xstrdup(fld(&b, jf[1]));
            do {
                if (ng == gcap) { group = xrealloc(group, (size_t)(gcap = gcap * 2 + 8) * sizeof *group); memset(group + ng, 0, (size_t)(gcap - ng) * sizeof *group); }
                struct line t = group[ng]; group[ng++] = b; b = t;
                hb = read_line(f2, &b);
            } while (hb && !strcoll(fld(&b, jf[1]), key));
            do {
                if (!only) for (int i = 0; i < ng; i++) emit(&a, &group[i]);
                ha = read_line(f1, &a);
            } while (ha && !strcoll(fld(&a, jf[0]), key));
            free(key);
        }
    }
    return finish();
}
