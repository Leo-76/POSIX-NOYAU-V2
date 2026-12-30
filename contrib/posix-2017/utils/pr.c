/* pr: paginate and arrange text in columns. */
#include "common.h"
#include <time.h>
static int cols = 1, across, double_space, expand_in, out_tabs, formfeed, noheader, suppress, merge, numbered;
static int length = 66, width = -1, offset, first_page = 1;
static char sep = 0, expand_char = '\t', out_char = '\t', num_char = '\t';
static int expand_gap = 8, out_gap = 8, num_width = 5;
static const char *header;
typedef struct { char **v; size_t n, cap, at; } Lines;
static void load(FILE *f, Lines *l) {
    char *line = NULL; size_t cap = 0; ssize_t n;
    while ((n = getline(&line, &cap, f)) >= 0) {
        if (n && line[n - 1] == '\n') line[--n] = 0;
        char *s = line;
        char *out = NULL; size_t len = 0;
        FILE *m = open_memstream(&out, &len);
        int col = 0;
        for (; *s; s++) {
            if (expand_in && *s == expand_char) { do putc(' ', m), col++; while (col % expand_gap); }
            else putc(*s, m), col++;
        }
        fclose(m);
        if (l->n == l->cap) l->v = xrealloc(l->v, (l->cap = l->cap * 2 + 256) * sizeof *l->v);
        l->v[l->n++] = out;
    }
    free(line);
}
static void option_gap(const char *s, char *c, int *gap) {
    if (*s && !isdigit((unsigned char)*s)) *c = *s++;
    if (*s) *gap = atoi(s);
    if (*gap <= 0) *gap = 8;
}
static void print_line(const char *s) {
    if (offset) printf("%*s", offset, "");
    if (!out_tabs) { puts(s); return; }
    int col = offset, pending = 0;
    for (; *s; s++) {
        if (*s == ' ') { pending++; col++; if (col % out_gap == 0 && pending > 1) { putchar(out_char); pending = 0; } continue; }
        while (pending) putchar(' '), pending--;
        putchar(*s); col++;
    }
    while (pending) putchar(' '), pending--;
    putchar('\n');
}
/* print the pages of one set of inputs */
static void pages(Lines *l, int nin, const char *title, time_t when) {
    int body = length - (noheader ? 0 : 10);
    if (body <= 0) body = length, noheader = 1;
    int rows = double_space ? (body + 1) / 2 : body;
    int ncol = merge ? nin : cols;
    int w = width > 0 ? width : (ncol > 1 ? (sep ? 512 : 72) : 512);
    int cw = ncol > 1 ? (sep ? (w - (ncol - 1)) / ncol : w / ncol) : w;
    if (ncol > 1 && cw < 2) die(1, "page width too small");
    size_t lineno = 1;
    for (int page = 1;; page++) {
        /* lines that go on this page */
        size_t avail = 0;
        for (int k = 0; k < nin; k++) if (l[k].at < l[k].n && l[k].n - l[k].at > avail) avail = l[k].n - l[k].at;
        if (!avail) break;
        size_t take = merge ? (avail < (size_t)rows ? avail : (size_t)rows) : (avail < (size_t)rows * (size_t)ncol ? avail : (size_t)rows * (size_t)ncol);
        size_t used_rows = merge ? take : (take + (size_t)ncol - 1) / (size_t)ncol;
        int show = page >= first_page;
        if (show && !noheader) {
            char date[64];
            strftime(date, sizeof date, "%b %e %H:%M %Y", localtime(&when));
            printf("\n\n%*s%s %s Page %d\n\n\n", offset, "", date, header ? header : title, page);
        }
        size_t printed = 0;
        for (size_t r = 0; r < used_rows; r++) {
            char *out = NULL; size_t len = 0;
            FILE *m = open_memstream(&out, &len);
            int pos = 0;
            for (int c = 0; c < ncol; c++) {
                const char *s = NULL;
                size_t idx = 0;
                if (merge) { if (l[c].at + r < l[c].n) s = l[c].v[l[c].at + r]; idx = lineno + r; }
                else {
                    size_t j;
                    if (across) j = r * (size_t)ncol + (size_t)c;
                    else {                        /* balance the last page */
                        size_t base = take / (size_t)ncol, extra = take % (size_t)ncol;
                        size_t mine = base + ((size_t)c < extra);
                        if (r >= mine) continue;
                        j = (size_t)c * base + ((size_t)c < extra ? (size_t)c : extra) + r;
                    }
                    if (j < take) s = l[0].v[l[0].at + j]; else continue;
                    idx = lineno + j;
                }
                int want = c * (sep ? cw + 1 : cw);
                if (c && sep) putc(sep, m), pos++;
                while (!sep && pos < want) putc(' ', m), pos++;
                int room = ncol > 1 ? (sep ? cw : cw - 1) : w;
                if (numbered && (!merge || !c)) {
                    char num[32]; int k = snprintf(num, sizeof num, "%*zu", num_width, idx);
                    fputs(num + (k > num_width ? k - num_width : 0), m);
                    putc(num_char, m);
                    int used = num_width + (num_char == '\t' ? 8 - (pos + num_width) % 8 : 1);
                    pos += used; room -= used;
                }
                if (s) {
                    int k = (int)strlen(s);
                    if ((ncol > 1 || width > 0) && k > room) k = room > 0 ? room : 0;
                    fwrite(s, 1, (size_t)k, m); pos += k;
                }
            }
            fclose(m);
            if (show) {
                print_line(out);
                printed++;
                if (double_space && (int)printed * 2 <= body) putchar('\n'), printed += 0;
            }
            free(out);
        }
        if (show && !noheader) {
            if (formfeed) putchar('\f');
            else {
                int done = (int)used_rows * (double_space ? 2 : 1);
                for (int k = done; k < body + 5; k++) putchar('\n');
            }
        }
        for (int k = 0; k < nin; k++) l[k].at += merge ? take : (k == 0 ? take : 0);
        lineno += take;
    }
}
int main(int argc, char **argv) {
    prog = "pr";
    int i = 1;
    for (; i < argc && (argv[i][0] == '-' || argv[i][0] == '+') && argv[i][1]; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "--")) { i++; break; }
        if (*a == '+') { first_page = atoi(a + 1); continue; }
        for (a++; *a; a++) {
            if (isdigit((unsigned char)*a)) { cols = (int)strtol(a, (char **)&a, 10); a--; continue; }
            const char *value = a[1] ? a + 1 : NULL;
            if (strchr("hlwo", *a)) {
                if (!value) value = i + 1 < argc ? argv[++i] : NULL;
                if (!value) die(1, "option needs an argument");
                if (*a == 'h') header = value; else if (*a == 'l') length = atoi(value); else if (*a == 'w') width = atoi(value); else offset = atoi(value);
                break;
            }
            if (*a == 'e') { expand_in = 1; option_gap(a + 1, &expand_char, &expand_gap); break; }
            if (*a == 'i') { out_tabs = 1; option_gap(a + 1, &out_char, &out_gap); break; }
            if (*a == 'n') { numbered = 1; const char *s = a + 1; if (*s && !isdigit((unsigned char)*s)) num_char = *s++; if (*s) num_width = atoi(s); if (num_width < 1) num_width = 5; break; }
            if (*a == 's') { sep = a[1] ? a[1] : '\t'; break; }
            switch (*a) {
            case 'a': across = 1; break; case 'd': double_space = 1; break; case 'F': case 'f': formfeed = 1; break;
            case 'm': merge = 1; break; case 'r': suppress = 1; break; case 't': noheader = 1; break;
            default: die(1, "unknown option -%c", *a);
            }
        }
    }
    if (cols > 1) expand_in = 1;
    time_t now = time(NULL);
    int nfiles = argc - i ? argc - i : 1;
    if (merge) {
        Lines *l = xrealloc(NULL, (size_t)nfiles * sizeof *l);
        memset(l, 0, (size_t)nfiles * sizeof *l);
        for (int k = 0; k < nfiles; k++) {
            FILE *f = argc > i ? input(argv[i + k]) : stdin;
            if (f) load(f, &l[k]), release(f);
        }
        pages(l, nfiles, "", now);
    } else for (int k = 0; k < nfiles; k++) {
        const char *name = argc > i ? argv[i + k] : "-";
        FILE *f = strcmp(name, "-") ? fopen(name, "r") : stdin;
        if (!f) { if (!suppress) warn(name); status = 1; continue; }
        Lines l = {0};
        struct stat st;
        time_t when = strcmp(name, "-") && !fstat(fileno(f), &st) ? st.st_mtime : now;
        load(f, &l); release(f);
        pages(&l, 1, strcmp(name, "-") ? name : "", when);
    }
    return finish();
}
