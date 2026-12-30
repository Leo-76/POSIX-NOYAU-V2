#include "common.h"
/* Expand a set description. `pad` is the length a [c*] repetition must fill up to. */
static int escape(const char **p) {
    const char *s = *p;
    if (*s != '\\' || !s[1]) { (*p)++; return (unsigned char)*s; }
    s++;
    if (*s >= '0' && *s <= '7') {
        int v = 0; for (int i = 0; i < 3 && *s >= '0' && *s <= '7'; i++) v = v * 8 + *s++ - '0';
        *p = s; return v & 255;
    }
    static const char from[] = "abfnrtv", to[] = "\a\b\f\n\r\t\v";
    const char *q = strchr(from, *s);
    *p = s + 1;
    return q ? (unsigned char)to[q - from] : (unsigned char)*s;
}
static size_t expand(const char *s, unsigned char *out, size_t pad) {
    static const char *const names[] = {"alnum","alpha","blank","cntrl","digit","graph","lower","print","punct","space","upper","xdigit"};
    static int (*const fns[])(int) = {isalnum,isalpha,isblank,iscntrl,isdigit,isgraph,islower,isprint,ispunct,isspace,isupper,isxdigit};
    size_t n = 0, fill_at = (size_t)-1; int fill = 0;
#define ADD(c) do { if (n < 4096) out[n++] = (unsigned char)(c); } while (0)
    while (*s) {
        if (s[0] == '[' && s[1] == ':') {
            const char *e = strstr(s + 2, ":]");
            int k = -1;
            for (int i = 0; e && i < 12; i++) if (strlen(names[i]) == (size_t)(e - s - 2) && !strncmp(names[i], s + 2, (size_t)(e - s - 2))) k = i;
            if (k >= 0) { for (int c = 0; c < 256; c++) if (fns[k](c)) ADD(c); s = e + 2; continue; }
        }
        if (s[0] == '[' && s[1] == '=' && s[2] && s[3] == '=' && s[4] == ']') { ADD(s[2]); s += 5; continue; }
        if (s[0] == '[' && s[1]) {
            const char *p = s + 1; int c = escape(&p);
            if (*p == '*') {
                const char *q = p + 1; char *e; long rep = strtol(q, &e, *q == '0' ? 8 : 10);
                if (*e == ']') {
                    if (rep > 0) while (rep-- && n < 4096) ADD(c); else fill_at = n, fill = c;
                    s = e + 1; continue;
                }
            }
        }
        int lo = escape(&s);
        if (*s == '-' && s[1]) {
            s++; int hi = escape(&s);
            if (hi < lo) die(1, "invalid range");
            for (int c = lo; c <= hi; c++) ADD(c);
        } else ADD(lo);
    }
    if (fill_at != (size_t)-1 && pad > n) {
        size_t extra = pad - n;
        memmove(out + fill_at + extra, out + fill_at, n - fill_at);
        memset(out + fill_at, fill, extra);
        n += extra;
    }
    return n;
}
int main(int argc, char **argv) {
    prog = "tr";
    int comp = 0, del = 0, squeeze = 0, c;
    while ((c = getopt(argc, argv, "cCds")) != -1) {
        if (c == 'c' || c == 'C') comp = 1; else if (c == 'd') del = 1; else if (c == 's') squeeze = 1; else return 2;
    }
    NEXT(argv, argc);
    int need = (del && !squeeze) || (squeeze && !del && argc == 1) ? 1 : 2;
    if (argc != need) die(2, "wrong number of operands");
    static unsigned char s1[8192], s2[8192];
    size_t n1 = expand(argv[0], s1, 0);
    char in1[256] = {0};
    for (size_t i = 0; i < n1; i++) in1[s1[i]] = 1;
    if (comp) { n1 = 0; for (int i = 0; i < 256; i++) if (!in1[i]) s1[n1++] = (unsigned char)i; for (int i = 0; i < 256; i++) in1[i] = !in1[i]; }
    size_t n2 = argc == 2 ? expand(argv[1], s2, n1) : 0;
    int map[256];
    for (int i = 0; i < 256; i++) map[i] = i;
    char sq[256] = {0};
    if (!del && argc == 2) {
        if (!n2) die(1, "string2 is empty");
        for (size_t i = 0; i < n1; i++) map[s1[i]] = s2[i < n2 ? i : n2 - 1];
    }
    if (squeeze) {
        const unsigned char *set = argc == 2 ? s2 : s1;
        size_t n = argc == 2 ? n2 : n1;
        for (size_t i = 0; i < n; i++) sq[set[i]] = 1;
    }
    int ch, last = -1;
    while ((ch = getchar()) != EOF) {
        if (del && in1[ch]) continue;
        if (!del) ch = map[ch];
        if (ch == last && sq[ch]) continue;
        putchar(ch);
        last = ch;
    }
    if (ferror(stdin)) warn("stdin");
    return finish();
}
