/* ctags: write a tags file for the function definitions, macros and typedefs of C sources. */
#include "common.h"
typedef struct { char *name, *file, *pattern; long line; } Tag;
static Tag *tags; static int ntags, cap, xref;
static void add(const char *name, const char *file, const char *text, long line) {
    for (int i = 0; i < ntags; i++) if (!strcmp(tags[i].name, name)) { fprintf(stderr, "ctags: duplicate entry %s ignored\n", name); return; }
    if (ntags == cap) tags = xrealloc(tags, (size_t)(cap = cap * 2 + 64) * sizeof *tags);
    tags[ntags++] = (Tag){xstrdup(name), xstrdup(file), xstrdup(text), line};
}
static void scan(const char *file) {
    FILE *f = fopen(file, "r");
    if (!f) { warn(file); return; }
    char **lines = NULL; size_t n = 0; char *line = NULL; size_t lcap = 0; ssize_t r;
    while ((r = getline(&line, &lcap, f)) >= 0) { if (r && line[r - 1] == '\n') line[r - 1] = 0; lines = xrealloc(lines, (n + 1) * sizeof *lines); lines[n++] = xstrdup(line); }
    fclose(f);
    int braces = 0, parens = 0, comment = 0, is_typedef = 0, params_done = 0, directive = 0;
    char cand[256] = "", last[256] = "";
    size_t cand_line = 0;
    for (size_t i = 0; i < n; i++) {
        const char *p = lines[i];
        if (!comment) {
            const char *q = p; while (isspace((unsigned char)*q)) q++;
            if (directive || *q == '#') {
                if (!directive) {
                    q++; while (isspace((unsigned char)*q)) q++;
                    if (!strncmp(q, "define", 6)) {
                        q += 6; while (isspace((unsigned char)*q)) q++;
                        size_t k = 0; while (isalnum((unsigned char)q[k]) || q[k] == '_') k++;
                        if (k && k < 255 && q[k] == '(') { char name[256]; memcpy(name, q, k); name[k] = 0; add(name, file, p, (long)i + 1); }
                    }
                }
                directive = *p && p[strlen(p) - 1] == '\\';
                continue;
            }
        }
        for (; *p; p++) {
            if (comment) { if (*p == '*' && p[1] == '/') comment = 0, p++; continue; }
            if (*p == '/' && p[1] == '*') { comment = 1; p++; continue; }
            if (*p == '/' && p[1] == '/') break;
            if (*p == '"' || *p == '\'') { char d = *p; for (p++; *p && *p != d; p++) if (*p == '\\' && p[1]) p++; if (!*p) break; continue; }
            if (isalpha((unsigned char)*p) || *p == '_') {
                size_t k = 0; while (isalnum((unsigned char)p[k]) || p[k] == '_') k++;
                if (k < 255) { memcpy(last, p, k); last[k] = 0; }
                if (!braces && !strcmp(last, "typedef")) is_typedef = 1;
                if (params_done && !is_typedef) params_done = 1;
                p += k - 1;
                continue;
            }
            if (*p == '{') { if (!braces && params_done && *cand) add(cand, file, lines[cand_line], (long)cand_line + 1); braces++; params_done = 0; *cand = 0; }
            else if (*p == '}') { if (braces) braces--; }
            else if (braces) continue;
            else if (*p == '(') { if (!parens && *last && !*cand) { strcpy(cand, last); cand_line = i; } parens++; }
            else if (*p == ')') { if (parens) parens--; if (!parens && *cand) params_done = 1; }
            else if (*p == ';' && !parens) {
                if (is_typedef && *last) add(last, file, lines[i], (long)i + 1);
                /* a ';' after the parameter list ends a prototype, unless old-style declarations follow */
                const char *next = p + 1; while (isspace((unsigned char)*next)) next++;
                if (params_done) { size_t j = i; int old = 0; while (j < n && j < i + 8) { if (lines[j][0] == '{') { old = 1; break; } if (strchr(lines[j], '(') && j > i) break; j++; } if (!old || j == i) { *cand = 0; params_done = 0; } }
                else *cand = 0;
                is_typedef = 0; *last = 0;
            } else if (*p == '=' || *p == ',') { if (!parens && !params_done) *cand = 0; }
        }
    }
    for (size_t i = 0; i < n; i++) free(lines[i]);
    free(lines); free(line);
}
static int compare(const void *a, const void *b) { return strcmp(((const Tag *)a)->name, ((const Tag *)b)->name); }
int main(int argc, char **argv) {
    prog = "ctags";
    const char *out = "tags";
    int c, append = 0;
    while ((c = getopt(argc, argv, "af:x")) != -1) { if (c == 'a') append = 1; else if (c == 'f') out = optarg; else if (c == 'x') xref = 1; else return 1; }
    for (int i = optind; i < argc; i++) scan(argv[i]);
    FILE *f = stdout;
    if (!xref && append) {                        /* merge with the existing entries */
        FILE *old = fopen(out, "r");
        if (old) {
            char line[4096];
            while (fgets(line, sizeof line, old)) {
                char *name = strtok(line, "\t"), *file = strtok(NULL, "\t"), *pat = strtok(NULL, "\n");
                if (!name || !file || !pat || *name == '!') continue;
                int seen = 0;
                for (int i = 0; i < ntags; i++) seen |= !strcmp(tags[i].name, name);
                if (seen) continue;
                if (ntags == cap) tags = xrealloc(tags, (size_t)(cap = cap * 2 + 64) * sizeof *tags);
                tags[ntags++] = (Tag){xstrdup(name), xstrdup(file), xstrdup(pat), 0};
            }
            fclose(old);
        }
    }
    if (ntags) qsort(tags, (size_t)ntags, sizeof *tags, compare);
    if (!xref && !(f = fopen(out, "w"))) die(1, "%s: %s", out, strerror(errno));
    for (int i = 0; i < ntags; i++) {
        if (xref) printf("%-16s %4ld %-16s %s\n", tags[i].name, tags[i].line, tags[i].file, tags[i].pattern);
        else if (!tags[i].line) fprintf(f, "%s\t%s\t%s\n", tags[i].name, tags[i].file, tags[i].pattern);
        else {
            fprintf(f, "%s\t%s\t/^", tags[i].name, tags[i].file);
            for (const char *p = tags[i].pattern; *p; p++) { if (*p == '\\' || *p == '/') putc('\\', f); putc(*p, f); }
            fputs("$/\n", f);
        }
    }
    if (f != stdout && fclose(f)) die(1, "write error");
    return finish();
}
