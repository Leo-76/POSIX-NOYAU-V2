#include "common.h"
struct type { char kind; int size; };
static struct type types[32]; static int ntypes;
static void addtype(const char *s) {
    while (*s) {
        struct type t = {*s++, 0};
        if (t.kind == 'a' || t.kind == 'c') t.size = 1;
        else if (strchr("doux", t.kind)) {
            if (isdigit((unsigned char)*s)) t.size = (int)strtol(s, (char **)&s, 10);
            else if (*s == 'C') t.size = 1, s++; else if (*s == 'S') t.size = 2, s++; else if (*s == 'L') t.size = 8, s++;
            else { t.size = 4; if (*s == 'I') s++; }
            if (t.size != 1 && t.size != 2 && t.size != 4 && t.size != 8) die(1, "bad type size");
        } else if (t.kind == 'f') {
            if (isdigit((unsigned char)*s)) t.size = (int)strtol(s, (char **)&s, 10);
            else if (*s == 'F') t.size = 4, s++; else if (*s == 'D') t.size = 8, s++; else t.size = 8;
            if (t.size != 4 && t.size != 8) die(1, "bad type size");
        } else die(1, "bad type");
        if (ntypes < 32) types[ntypes++] = t;
    }
}
static int width(struct type t) {      /* characters one unit needs, without the leading space */
    int i = t.size == 1 ? 0 : t.size == 2 ? 1 : t.size == 4 ? 2 : 3;
    switch (t.kind) {
    case 'a': case 'c': return 3;
    case 'o': return (int[]){3, 6, 11, 22}[i];
    case 'd': return (int[]){4, 6, 11, 20}[i];
    case 'u': return (int[]){3, 5, 10, 20}[i];
    case 'x': return 2 * t.size;
    default: return t.size == 4 ? 15 : 24;
    }
}
static void unit(struct type t, const unsigned char *p, int w) {
    char s[64];
    uint64_t v = 0; memcpy(&v, p, (size_t)t.size);
    switch (t.kind) {
    case 'o': snprintf(s, sizeof s, "%0*llo", width(t), (unsigned long long)v); break;
    case 'x': snprintf(s, sizeof s, "%0*llx", width(t), (unsigned long long)v); break;
    case 'u': snprintf(s, sizeof s, "%llu", (unsigned long long)v); break;
    case 'd': { int sh = 64 - 8 * t.size; snprintf(s, sizeof s, "%lld", (long long)((int64_t)(v << sh) >> sh)); break; }
    case 'f':
        if (t.size == 4) { float f; memcpy(&f, p, 4); snprintf(s, sizeof s, "%.8g", f); }
        else { double d; memcpy(&d, p, 8); snprintf(s, sizeof s, "%.17g", d); }
        break;
    case 'a': {
        static const char *const n[] = {"nul","soh","stx","etx","eot","enq","ack","bel","bs","ht","nl","vt","ff","cr","so","si","dle","dc1","dc2","dc3","dc4","nak","syn","etb","can","em","sub","esc","fs","gs","rs","us","sp"};
        int c = *p & 127;
        if (c <= 32) snprintf(s, sizeof s, "%s", n[c]); else if (c == 127) strcpy(s, "del"); else snprintf(s, sizeof s, "%c", c);
        break;
    }
    default: {
        int c = *p;
        const char *e = c == 0 ? "\\0" : c == '\a' ? "\\a" : c == '\b' ? "\\b" : c == '\f' ? "\\f" : c == '\n' ? "\\n" : c == '\r' ? "\\r" : c == '\t' ? "\\t" : c == '\v' ? "\\v" : NULL;
        if (e) strcpy(s, e); else if (c >= 32 && c < 127) snprintf(s, sizeof s, "%c", c); else snprintf(s, sizeof s, "%03o", c);
    }
    }
    printf("%*s", w, s);
}
static long long offset(const char *s) {
    char *e; long long v = strtoll(s, &e, 0);
    if (*e == 'b') v *= 512, e++; else if (*e == 'k') v *= 1024, e++; else if (*e == 'm') v *= 1048576, e++;
    if (*e || v < 0) die(1, "invalid offset");
    return v;
}
int main(int argc, char **argv) {
    prog = "od";
    char radix = 'o'; long long skip = 0, limit = -1; int verbose = 0, c;
    while ((c = getopt(argc, argv, "A:j:N:t:vbcdosx")) != -1) {
        switch (c) {
        case 'A': radix = *optarg; if (!strchr("doxn", radix)) die(1, "bad address base"); break;
        case 'j': skip = offset(optarg); break; case 'N': limit = offset(optarg); break;
        case 't': addtype(optarg); break; case 'v': verbose = 1; break;
        case 'b': addtype("o1"); break; case 'c': addtype("c"); break; case 'd': addtype("u2"); break;
        case 'o': addtype("o2"); break; case 's': addtype("d2"); break; case 'x': addtype("x2"); break;
        default: return 1;
        }
    }
    if (!ntypes) addtype("o2");
    NEXT(argv, argc);
    /* columns per byte, so that the types line up */
    int per = 0;
    for (int i = 0; i < ntypes; i++) { int w = (width(types[i]) + 1 + types[i].size - 1) / types[i].size; if (w > per) per = w; }
    int fi = 0; FILE *f = input(argc ? argv[fi++] : NULL);
    unsigned char line[16], prev[16]; int have_prev = 0, starred = 0;
    long long at = 0, done = 0;
    size_t n = 0;
    for (;;) {
        int ch = EOF;
        while (limit < 0 || done < limit) {
            while (f && (ch = getc(f)) == EOF) { release(f); f = fi < argc ? input(argv[fi++]) : NULL; }
            if (!f || ch == EOF) break;
            if (skip) { skip--; at++; ch = EOF; continue; }
            break;
        }
        int got = ch != EOF && (limit < 0 || done < limit);
        if (got) { line[n++] = (unsigned char)ch; done++; }
        if (n == 16 || (!got && n)) {
            if (!verbose && have_prev && n == 16 && !memcmp(line, prev, 16)) { if (!starred) puts("*"); starred = 1; }
            else {
                starred = 0;
                memset(line + n, 0, 16 - n);
                for (int i = 0; i < ntypes; i++) {
                    if (radix != 'n') {
                        if (!i) printf(radix == 'o' ? "%07llo" : radix == 'd' ? "%07lld" : "%06llx", at);
                        else printf("%*s", radix == 'x' ? 6 : 7, "");
                    }
                    for (size_t k = 0; k < n; k += (size_t)types[i].size) unit(types[i], line + k, per * types[i].size);
                    putchar('\n');
                }
                memcpy(prev, line, 16); have_prev = n == 16;
            }
            at += (long long)n; n = 0;
        }
        if (!got) break;
    }
    if (skip) die(1, "cannot skip past end of input");
    if (radix != 'n') printf(radix == 'o' ? "%07llo\n" : radix == 'd' ? "%07lld\n" : "%06llx\n", at);
    return finish();
}
