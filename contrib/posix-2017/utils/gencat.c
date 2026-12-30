/* gencat: compile message text files into the catalogue format read by catopen(). */
#include "common.h"
typedef struct { uint32_t set, msg; char *text; } Msg;
static Msg *m; static size_t n, cap;
static void put(uint32_t set, uint32_t msg, char *text) {
    for (size_t i = 0; i < n; i++) if (m[i].set == set && m[i].msg == msg) {
        free(m[i].text);
        if (text) m[i].text = text; else m[i] = m[--n];
        return;
    }
    if (!text) return;
    if (n == cap) m = xrealloc(m, (cap = cap * 2 + 32) * sizeof *m);
    m[n++] = (Msg){set, msg, text};
}
static void load_catalog(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    char *d = NULL; size_t len = 0, c = 0, r;
    do { if (len + 4096 > c) d = xrealloc(d, c = c * 2 + 8192); r = fread(d + len, 1, 4096, f); len += r; } while (r);
    fclose(f);
    uint32_t count = 0;
    if (len < 12 || memcmp(d, "P17CAT1", 8)) die(1, "%s: not a message catalogue", path);
    memcpy(&count, d + 8, 4);
    if (count > (len - 12) / 12 || d[len - 1]) die(1, "%s: damaged catalogue", path);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t e[3]; memcpy(e, d + 12 + 12 * (size_t)i, 12);
        if (e[2] < len) put(e[0], e[1], xstrdup(d + e[2]));
    }
    free(d);
}
static void source(const char *path) {
    FILE *f = input(path);
    if (!f) exit(1);
    uint32_t set = 1;
    int quote = 0;
    char *line = NULL; size_t lc = 0; ssize_t r;
    while ((r = getline(&line, &lc, f)) >= 0) {
        if (r && line[r - 1] == '\n') line[--r] = 0;
        if (*line == '$') {
            if (!strncmp(line, "$set", 4) && isspace((unsigned char)line[4])) set = (uint32_t)strtoul(line + 4, NULL, 10);
            else if (!strncmp(line, "$delset", 7) && isspace((unsigned char)line[7])) {
                uint32_t s = (uint32_t)strtoul(line + 7, NULL, 10);
                for (size_t i = 0; i < n;) if (m[i].set == s) { free(m[i].text); m[i] = m[--n]; } else i++;
            } else if (!strncmp(line, "$quote", 6)) { char *p = line + 6; while (isspace((unsigned char)*p)) p++; quote = (unsigned char)*p; }
            continue;
        }
        if (!isdigit((unsigned char)*line)) continue;
        char *p;
        uint32_t id = (uint32_t)strtoul(line, &p, 10);
        if (!*p) { put(set, id, NULL); continue; }          /* a number alone deletes the message */
        if (*p == ' ' || *p == '\t') p++;
        int quoted = quote && (unsigned char)*p == quote;
        if (quoted) p++;
        char *text = NULL; size_t tl = 0;
        FILE *t = open_memstream(&text, &tl);
        for (;;) {
            if (!*p) break;
            if (quoted && (unsigned char)*p == quote) break;
            if (*p == '\\') {
                p++;
                if (!*p) {                                    /* continuation line */
                    if ((r = getline(&line, &lc, f)) < 0) break;
                    if (r && line[r - 1] == '\n') line[--r] = 0;
                    p = line;
                    continue;
                }
                const char *k = strchr("ntvbrf", *p);
                if (k) putc("\n\t\v\b\r\f"[k - "ntvbrf"], t), p++;
                else if (*p >= '0' && *p <= '7') { int v = 0; for (int i = 0; i < 3 && *p >= '0' && *p <= '7'; i++) v = v * 8 + *p++ - '0'; putc(v, t); }
                else putc(*p++, t);
                continue;
            }
            putc(*p++, t);
        }
        fclose(t);
        put(set, id, text);
    }
    free(line);
    if (f != stdin) fclose(f);
}
static int order(const void *a, const void *b) { const Msg *x = a, *y = b; return x->set != y->set ? (x->set < y->set ? -1 : 1) : x->msg < y->msg ? -1 : x->msg > y->msg; }
int main(int argc, char **argv) {
    prog = "gencat";
    if (argc < 3) die(1, "usage: gencat catfile msgfile...");
    const char *cat = argv[1];
    if (strcmp(cat, "-")) load_catalog(cat);
    for (int i = 2; i < argc; i++) source(argv[i]);
    if (n) qsort(m, n, sizeof *m, order);
    FILE *f = strcmp(cat, "-") ? fopen(cat, "w") : stdout;
    if (!f) die(1, "%s: %s", cat, strerror(errno));
    uint32_t count = (uint32_t)n, off = 12 + 12 * count;
    fwrite("P17CAT1", 1, 8, f);
    fwrite(&count, 4, 1, f);
    for (size_t i = 0; i < n; i++) { uint32_t e[3] = {m[i].set, m[i].msg, off}; fwrite(e, 4, 3, f); off += (uint32_t)strlen(m[i].text) + 1; }
    for (size_t i = 0; i < n; i++) fwrite(m[i].text, 1, strlen(m[i].text) + 1, f);
    if (!n) putc(0, f);
    if (fflush(f) || ferror(f)) die(1, "write error");
    return 0;
}
