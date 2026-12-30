/* file: classify files by type and content. */
#define _GNU_SOURCE                             /* memmem */
#include "common.h"
static int follow = 1, no_defaults;
typedef struct { int level; long off; char type; int size; int has_mask; unsigned long long mask; char op; unsigned long long num; char str[128]; int slen; char msg[128]; } Magic;
static Magic *magic; static int nmagic;
static int unescape(const char *s, char *out, size_t n) {
    size_t k = 0;
    while (*s && *s != ' ' && *s != '\t' && k + 1 < n) {
        if (*s == '\\' && s[1]) {
            s++;
            if (*s >= '0' && *s <= '7') { int v = 0; for (int i = 0; i < 3 && *s >= '0' && *s <= '7'; i++) v = v * 8 + *s++ - '0'; out[k++] = (char)v; continue; }
            const char *f = strchr("ntrfvab", *s);
            out[k++] = f ? "\n\t\r\f\v\a\b"[f - "ntrfvab"] : *s; s++;
        } else out[k++] = *s++;
    }
    out[k] = 0;
    return (int)k;
}
/* lines of the POSIX magic file format: offset type value message */
static void load_magic(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) die(1, "%s: %s", path, strerror(errno));
    char line[512];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\n")] = 0;
        char *p = line;
        if (!*p || *p == '#') continue;
        Magic m = {0};
        while (*p == '>') m.level++, p++;
        m.off = strtol(p, &p, 0);
        while (isspace((unsigned char)*p)) p++;
        if (*p == 's' && (p[1] == ' ' || p[1] == '\t' || !strncmp(p, "string", 6))) { m.type = 's'; p += strcspn(p, " \t"); }
        else {
            if (*p == 'd' || *p == 'u') { m.type = *p++; m.size = 4; if (strchr("CSIL", *p) && *p) m.size = *p == 'C' ? 1 : *p == 'S' ? 2 : *p == 'I' ? 4 : 8, p++; else if (isdigit((unsigned char)*p)) m.size = (int)strtol(p, &p, 10); }
            else if (!strncmp(p, "byte", 4)) m.type = 'd', m.size = 1, p += 4; else if (!strncmp(p, "short", 5)) m.type = 'd', m.size = 2, p += 5;
            else if (!strncmp(p, "long", 4)) m.type = 'd', m.size = 4, p += 4; else continue;
            if (*p == '&') m.has_mask = 1, m.mask = strtoull(p + 1, &p, 0);
        }
        while (isspace((unsigned char)*p)) p++;
        m.op = '=';
        if (m.type == 's') { m.slen = unescape(p, m.str, sizeof m.str); while (*p && *p != ' ' && *p != '\t') p += *p == '\\' && p[1] ? 2 : 1; }
        else { if (strchr("=<>&^x!", *p) && *p) m.op = *p++; if (m.op != 'x') m.num = strtoull(p, &p, 0); else p += strcspn(p, " \t"); }
        while (isspace((unsigned char)*p)) p++;
        snprintf(m.msg, sizeof m.msg, "%s", p);
        magic = xrealloc(magic, (size_t)(nmagic + 1) * sizeof *magic);
        magic[nmagic++] = m;
    }
    fclose(f);
}
static int try_magic(const unsigned char *b, size_t n) {
    for (int i = 0; i < nmagic; i++) {
        if (magic[i].level) continue;
        int printed = 0, depth = 0;
        for (int k = i; k < nmagic && (k == i || magic[k].level); k++) {
            const Magic *m = &magic[k];
            if (m->level > depth) continue;
            depth = m->level;
            unsigned long long v = 0;
            int hit = 0;
            if (m->type == 's') hit = m->off + m->slen <= (long)n && !memcmp(b + m->off, m->str, (size_t)m->slen);
            else if (m->off + m->size <= (long)n) {
                for (int j = m->size - 1; j >= 0; j--) v = v << 8 | b[m->off + j];
                if (m->has_mask) v &= m->mask;
                unsigned long long want = m->num;
                if (m->size < 8) want &= (1ULL << 8 * m->size) - 1;
                hit = m->op == 'x' || (m->op == '=' ? v == want : m->op == '!' ? v != want : m->op == '<' ? v < want : m->op == '>' ? v > want : m->op == '&' ? (v & want) == want : (~v & want) == want);
            }
            if (!hit) continue;
            if (printed && *m->msg) putchar(' ');
            if (strchr(m->msg, '%') && m->type != 's') printf(m->msg, (unsigned)v); else fputs(m->msg, stdout);
            printed |= *m->msg != 0;
            depth = m->level + 1;
        }
        if (printed) return 1;
    }
    return 0;
}
static int has(const unsigned char *b, size_t n, size_t off, const char *s, size_t len) { return off + len <= n && !memcmp(b + off, s, len); }
static const char *describe(const unsigned char *b, size_t n) {
#define SIG(off, s) has(b, n, off, s, sizeof s - 1)
    if (SIG(0, "\177ELF")) {
        static char out[64];
        int type = n > 17 ? b[16] : 0;
        snprintf(out, sizeof out, "ELF %s-bit %s", n > 4 && b[4] == 2 ? "64" : "32", type == 1 ? "relocatable" : type == 2 ? "executable" : type == 3 ? "shared object" : type == 4 ? "core file" : "object");
        return out;
    }
    if (SIG(257, "ustar")) return "POSIX tar archive";
    if (SIG(0, "070707")) return "cpio archive";
    if (SIG(0, "!<arch>\n")) return "current ar archive";
    if (SIG(0, "\037\235")) return "compressed data";
    if (SIG(0, "\037\213")) return "gzip compressed data";
    if (SIG(0, "PK\003\004")) return "Zip archive data";
    if (SIG(0, "\x89PNG\r\n")) return "PNG image data";
    if (SIG(0, "\xff\xd8\xff")) return "JPEG image data";
    if (SIG(0, "GIF8")) return "GIF image data";
    if (SIG(0, "%PDF-")) return "PDF document";
    size_t i = 0;
    int high = 0, utf8 = 1;
    for (; i < n; i++) {
        unsigned char c = b[i];
        if (c < 32 && !strchr("\n\t\r\f\v\b\033", c)) return "data";
        if (c == 127) return "data";
        if (c >= 128) {
            high = 1;
            int need = c >= 0xc2 && c <= 0xdf ? 1 : (c & 0xf0) == 0xe0 ? 2 : c >= 0xf0 && c <= 0xf4 ? 3 : -1;
            if (need < 0) { utf8 = 0; continue; }
            for (int k = 0; k < need && i + 1 < n; k++) if ((b[++i] & 0xc0) != 0x80) utf8 = 0;
        }
    }
    if (SIG(0, "#!")) {
        if (memmem(b, n < 64 ? n : 64, "sh", 2)) return "shell script";
        if (memmem(b, n < 64 ? n : 64, "awk", 3)) return "awk program text";
        return "script text";
    }
    if (memmem(b, n, "#include", 8)) return "c program text";
    if (n && !high) return "ASCII text";
    if (utf8) return "UTF-8 text";
    return "text";
}
int main(int argc, char **argv) {
    prog = "file";
    int c, inspect = 1, extra = 0;
    while ((c = getopt(argc, argv, "dhim:M:")) != -1) {
        if (c == 'h') follow = 0; else if (c == 'i') inspect = 0; else if (c == 'd') extra = 1;
        else if (c == 'm') load_magic(optarg); else if (c == 'M') load_magic(optarg), no_defaults = !extra; else return 1;
    }
    for (int i = optind; i < argc; i++) {
        printf("%s: ", argv[i]);
        struct stat s;
        if (lstat(argv[i], &s)) { printf("cannot open\n"); continue; }
        if (S_ISLNK(s.st_mode)) {
            struct stat t;
            if (follow && !stat(argv[i], &t)) s = t;
            else { char l[PATH_MAX]; ssize_t n = readlink(argv[i], l, sizeof l - 1); l[n < 0 ? 0 : n] = 0; printf("symbolic link to %s\n", l); continue; }
        }
        if (S_ISDIR(s.st_mode)) puts("directory");
        else if (S_ISFIFO(s.st_mode)) puts("fifo");
        else if (S_ISSOCK(s.st_mode)) puts("socket");
        else if (S_ISBLK(s.st_mode)) puts("block special");
        else if (S_ISCHR(s.st_mode)) puts("character special");
        else if (!inspect) puts("regular file");
        else if (!s.st_size) puts("empty");
        else {
            static unsigned char b[65536];
            FILE *f = fopen(argv[i], "r");
            if (!f) { puts("cannot open"); continue; }
            size_t n = fread(b, 1, sizeof b, f);
            fclose(f);
            if (try_magic(b, n)) putchar('\n');
            else puts(no_defaults ? "data" : describe(b, n));
        }
    }
    return finish();
}
