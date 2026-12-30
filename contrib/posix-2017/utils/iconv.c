/* iconv: codeset conversion between UTF-8, UTF-16, UTF-32, ISO-8859-1, ISO-8859-15 and US-ASCII. */
#include "common.h"
enum { U8, U16, U16LE, U16BE, U32, U32LE, U32BE, L1, L15, ASCII };
static const struct { const char *name; int id; } sets[] = {
    {"UTF-8", U8}, {"UTF-16", U16}, {"UTF-16LE", U16LE}, {"UTF-16BE", U16BE}, {"UTF-32", U32}, {"UTF-32LE", U32LE}, {"UTF-32BE", U32BE},
    {"ISO-8859-1", L1}, {"LATIN1", L1}, {"ISO-8859-15", L15}, {"LATIN9", L15}, {"US-ASCII", ASCII}, {"ASCII", ASCII}, {"ANSI_X3.4-1968", ASCII}};
static const unsigned short l15[][2] = {{0xa4,0x20ac},{0xa6,0x160},{0xa8,0x161},{0xb4,0x17d},{0xb8,0x17e},{0xbc,0x152},{0xbd,0x153},{0xbe,0x178}};
static int lookup(const char *s) {
    for (size_t i = 0; i < sizeof sets / sizeof *sets; i++) {
        const char *a = s, *b = sets[i].name;
        for (;;) {                               /* ignore case, '-' and '_' */
            while (*a == '-' || *a == '_') a++;
            while (*b == '-' || *b == '_') b++;
            if (toupper((unsigned char)*a) != toupper((unsigned char)*b) || !*a) break;
            a++, b++;
        }
        if (!*a && !*b) return sets[i].id;
    }
    die(1, "unsupported codeset: %s", s);
}
static unsigned char *in; static size_t len, at;
static int big = 1;                              /* byte order for UTF-16/32 without suffix */
/* 1 decoded, 0 invalid (at advanced past the bad unit), -1 truncated */
static int decode(int set, unsigned long *cp) {
    unsigned char *p = in + at;
    size_t left = len - at;
    if (set == ASCII) { *cp = *p; at++; return *p < 128; }
    if (set == L1 || set == L15) {
        *cp = *p; at++;
        if (set == L15) for (int i = 0; i < 8; i++) if (*cp == l15[i][0]) { *cp = l15[i][1]; break; }
        return 1;
    }
    if (set == U8) {
        int n = *p < 0x80 ? 1 : *p >= 0xc2 && *p <= 0xdf ? 2 : (*p & 0xf0) == 0xe0 ? 3 : *p >= 0xf0 && *p <= 0xf4 ? 4 : 0;
        if (!n) { at++; return 0; }
        if ((size_t)n > left) { at = len; return -1; }
        unsigned long v = n == 1 ? *p : *p & (0x7f >> n);
        for (int i = 1; i < n; i++) { if ((p[i] & 0xc0) != 0x80) { at++; return 0; } v = v << 6 | (p[i] & 0x3f); }
        if ((n == 3 && (v < 0x800 || (v >= 0xd800 && v < 0xe000))) || (n == 4 && (v < 0x10000 || v > 0x10ffff))) { at++; return 0; }
        at += (size_t)n; *cp = v; return 1;
    }
    int w = set >= U32 ? 4 : 2, be = set == U16BE || set == U32BE || ((set == U16 || set == U32) && big);
    if (left < (size_t)w) { at = len; return -1; }
    unsigned long v = 0;
    for (int i = 0; i < w; i++) v = v << 8 | p[be ? i : w - 1 - i];
    at += (size_t)w;
    if (w == 2 && v >= 0xd800 && v < 0xdc00) {
        if (len - at < 2) { at = len; return -1; }
        unsigned long low = be ? (unsigned long)in[at] << 8 | in[at + 1] : (unsigned long)in[at + 1] << 8 | in[at];
        if (low < 0xdc00 || low >= 0xe000) return 0;
        at += 2; v = 0x10000 + ((v - 0xd800) << 10) + (low - 0xdc00);
    } else if ((v >= 0xd800 && v < 0xe000) || v > 0x10ffff) return 0;
    *cp = v; return 1;
}
static void unit(unsigned long v, int w, int be) { for (int i = 0; i < w; i++) putchar((int)(v >> 8 * (be ? w - 1 - i : i) & 0xff)); }
static int encode(int set, unsigned long c) {
    if (set == ASCII) { if (c > 127) return 0; putchar((int)c); }
    else if (set == L1) { if (c > 255) return 0; putchar((int)c); }
    else if (set == L15) {
        for (int i = 0; i < 8; i++) { if (c == l15[i][1]) { putchar(l15[i][0]); return 1; } if (c == l15[i][0]) return 0; }
        if (c > 255) return 0;
        putchar((int)c);
    } else if (set == U8) {
        if (c < 0x80) putchar((int)c);
        else if (c < 0x800) putchar((int)(0xc0 | c >> 6)), putchar((int)(0x80 | (c & 63)));
        else if (c < 0x10000) putchar((int)(0xe0 | c >> 12)), putchar((int)(0x80 | (c >> 6 & 63))), putchar((int)(0x80 | (c & 63)));
        else putchar((int)(0xf0 | c >> 18)), putchar((int)(0x80 | (c >> 12 & 63))), putchar((int)(0x80 | (c >> 6 & 63))), putchar((int)(0x80 | (c & 63)));
    } else {
        int w = set >= U32 ? 4 : 2, be = set != U16LE && set != U32LE;
        static int bom;
        if ((set == U16 || set == U32) && !bom) unit(0xfeff, w, 1), bom = 1;
        if (w == 2 && c > 0xffff) { c -= 0x10000; unit(0xd800 + (c >> 10), 2, be); unit(0xdc00 + (c & 0x3ff), 2, be); }
        else unit(c, w, be);
    }
    return 1;
}
int main(int argc, char **argv) {
    prog = "iconv";
    const char *from = "UTF-8", *to = "UTF-8";
    int c, omit = 0, silent = 0, list = 0;
    while ((c = getopt(argc, argv, "cslf:t:")) != -1) { if (c == 'c') omit = 1; else if (c == 's') silent = 1; else if (c == 'l') list = 1; else if (c == 'f') from = optarg; else if (c == 't') to = optarg; else return 1; }
    if (list) { for (size_t i = 0; i < sizeof sets / sizeof *sets; i++) puts(sets[i].name); return finish(); }
    int src = lookup(from), dst = lookup(to), bad = 0;
    for (int i = optind; i < argc || (i == optind && optind == argc); i++) {
        FILE *f = input(i < argc ? argv[i] : "-");
        if (!f) continue;
        size_t cap = 0; len = at = 0;
        int ch; while ((ch = getc(f)) != EOF) { if (len == cap) in = xrealloc(in, cap = cap * 2 + 4096); in[len++] = (unsigned char)ch; }
        release(f);
        big = 1;
        if ((src == U16 || src == U32) && len >= (size_t)(src == U16 ? 2 : 4)) {
            if (src == U16 && (in[0] == 0xfe && in[1] == 0xff)) at = 2;
            else if (src == U16 && (in[0] == 0xff && in[1] == 0xfe)) at = 2, big = 0;
            else if (src == U32 && !memcmp(in, "\0\0\xfe\xff", 4)) at = 4;
            else if (src == U32 && !memcmp(in, "\xff\xfe\0\0", 4)) at = 4, big = 0;
        }
        while (at < len) {
            unsigned long cp;
            size_t where = at;
            int r = decode(src, &cp);
            if (r == 1 && encode(dst, cp)) continue;
            bad = 1;
            if (!omit) {
                if (!silent) fprintf(stderr, "iconv: %s at position %zu\n", r == -1 ? "incomplete character" : "cannot convert input", where);
                fflush(stdout);
                return 1;
            }
        }
    }
    finish();
    return status || bad;
}
