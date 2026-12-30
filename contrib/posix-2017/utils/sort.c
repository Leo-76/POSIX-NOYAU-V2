#include "common.h"
struct opts { int b, d, f, i, n, r; };
struct key { long sf, sc, ef, ec; int bend; struct opts o; int has_opts; };
static struct key keys[32];
static int nkeys, tsep = -1, unique;
static struct opts global;

/* start of field n (0-based) */
static const char *field(const char *s, const char *end, long n) {
    for (long i = 0; i < n && s < end; i++) {
        if (tsep >= 0) { while (s < end && *s != tsep) s++; if (s < end) s++; }
        else { while (s < end && isblank((unsigned char)*s)) s++; while (s < end && !isblank((unsigned char)*s)) s++; }
    }
    return s;
}
static void extract(const char *s, const struct key *k, const struct opts *o, const char **from, const char **to) {
    const char *end = s + strlen(s), *a = field(s, end, k->sf - 1), *b = end;
    if (o->b) while (a < end && isblank((unsigned char)*a)) a++;
    a += k->sc - 1 < end - a ? k->sc - 1 : end - a;
    if (k->ef) {
        const char *fs = field(s, end, k->ef - 1);
        if (!k->ec) {
            b = fs;
            if (tsep >= 0) while (b < end && *b != tsep) b++;
            else { while (b < end && isblank((unsigned char)*b)) b++; while (b < end && !isblank((unsigned char)*b)) b++; }
        } else {
            if (k->bend) while (fs < end && isblank((unsigned char)*fs)) fs++;
            b = fs + (k->ec < end - fs ? k->ec : end - fs);
        }
    }
    *from = a; *to = b > a ? b : a;
}
/* compare decimal strings digit by digit: no precision limit */
static int numcmp(const char *a, const char *ae, const char *b, const char *be) {
    const char *p[2] = {a, b}, *e[2] = {ae, be}, *ip[2], *fp[2];
    size_t il[2], fl[2];
    int neg[2], zero[2];
    for (int i = 0; i < 2; i++) {
        const char *s = p[i];
        while (s < e[i] && isblank((unsigned char)*s)) s++;
        neg[i] = s < e[i] && *s == '-'; s += neg[i];
        while (s < e[i] && *s == '0') s++;
        ip[i] = s; while (s < e[i] && isdigit((unsigned char)*s)) s++; il[i] = (size_t)(s - ip[i]);
        fp[i] = s; fl[i] = 0;
        if (s < e[i] && *s == '.') { fp[i] = ++s; while (s < e[i] && isdigit((unsigned char)*s)) s++; fl[i] = (size_t)(s - fp[i]); }
        while (fl[i] && fp[i][fl[i] - 1] == '0') fl[i]--;
        zero[i] = !il[i] && !fl[i];
        if (zero[i]) neg[i] = 0;
    }
    if (neg[0] != neg[1]) return neg[0] ? -1 : 1;
    int r = il[0] != il[1] ? (il[0] < il[1] ? -1 : 1) : memcmp(ip[0], ip[1], il[0]);
    if (!r) r = memcmp(fp[0], fp[1], fl[0] < fl[1] ? fl[0] : fl[1]);
    if (!r && fl[0] != fl[1]) r = fl[0] < fl[1] ? -1 : 1;
    return neg[0] ? -r : r;
}
static int textcmp(const char *a, const char *ae, const char *b, const char *be, const struct opts *o) {
    for (;;) {
        for (int k = 0; k < 2; k++) {
            const char **p = k ? &b : &a, *e = k ? be : ae;
            while (*p < e && ((o->d && !isblank((unsigned char)**p) && !isalnum((unsigned char)**p)) || (o->i && !isprint((unsigned char)**p)))) (*p)++;
        }
        if (a >= ae || b >= be) return (a < ae) - (b < be);
        int x = (unsigned char)*a++, y = (unsigned char)*b++;
        if (o->f) x = toupper(x), y = toupper(y);
        if (x != y) return x < y ? -1 : 1;
    }
}
static int compare_keys(const char *a, const char *b) {
    for (int i = 0; i < nkeys; i++) {
        const struct opts *o = keys[i].has_opts ? &keys[i].o : &global;
        const char *a1, *a2, *b1, *b2;
        extract(a, &keys[i], o, &a1, &a2); extract(b, &keys[i], o, &b1, &b2);
        int r = o->n ? numcmp(a1, a2, b1, b2) : textcmp(a1, a2, b1, b2, o);
        if (r) return o->r ? -r : r;
    }
    return 0;
}
static int compare(const void *x, const void *y) {
    const char *a = *(char *const *)x, *b = *(char *const *)y;
    int r = compare_keys(a, b);
    if (r || unique) return r;
    r = strcmp(a, b);
    return global.r ? -r : r;
}
static int flag(struct opts *o, int c) {
    switch (c) { case 'b': o->b = 1; break; case 'd': o->d = 1; break; case 'f': o->f = 1; break;
    case 'i': o->i = 1; break; case 'n': o->n = 1; break; case 'r': o->r = 1; break; default: return 0; }
    return 1;
}
static void keydef(const char *s) {
    if (nkeys == 32) die(2, "too many keys");
    struct key k = {.sc = 1};
    char *e;
    k.sf = strtol(s, &e, 10);
    if (*e == '.') k.sc = strtol(e + 1, &e, 10);
    for (; *e && *e != ','; e++) { if (!flag(&k.o, *e)) die(2, "bad key %s", s); k.has_opts = 1; }
    if (*e == ',') {
        k.ef = strtol(e + 1, &e, 10);
        if (*e == '.') k.ec = strtol(e + 1, &e, 10);
        for (; *e; e++) { if (*e == 'b') k.bend = 1; else if (!flag(&k.o, *e)) die(2, "bad key %s", s); else k.has_opts = 1; }
    }
    if (k.sf < 1 || k.sc < 1) die(2, "bad key %s", s);
    keys[nkeys++] = k;
}
int main(int argc, char **argv) {
    prog = "sort";
    setlocale(LC_CTYPE, "");
    int check = 0, c;
    const char *out = NULL;
    while ((c = getopt(argc, argv, "cCmubdfinrt:o:k:")) != -1) {
        if (c == 'c') check = 1; else if (c == 'C') check = 2; else if (c == 'm') {} else if (c == 'u') unique = 1;
        else if (c == 't') { if (strlen(optarg) != 1) die(2, "separator must be one byte"); tsep = (unsigned char)*optarg; }
        else if (c == 'o') out = optarg; else if (c == 'k') keydef(optarg); else if (!flag(&global, c)) return 2;
    }
    NEXT(argv, argc);
    if (!nkeys) keys[nkeys++] = (struct key){.sf = 1, .sc = 1};
    char **v = NULL; size_t n = 0, cap = 0;
    for (int i = 0; i < argc || (!argc && !i); i++) {
        FILE *f = input(argc ? argv[i] : NULL);
        if (!f) return 2;
        char *line = NULL; size_t lc = 0; ssize_t r;
        while ((r = getline(&line, &lc, f)) > 0) {
            if (line[r - 1] == '\n') line[r - 1] = 0;
            if (n == cap) v = xrealloc(v, (cap = cap * 2 + 1024) * sizeof *v);
            v[n++] = xstrdup(line);
        }
        free(line);
        release(f);
    }
    if (check) {
        for (size_t i = 1; i < n; i++) {
            int r = compare(&v[i - 1], &v[i]);
            if (r > 0 || (unique && !r)) { if (check == 1) fprintf(stderr, "sort: disorder: %s\n", v[i]); return 1; }
        }
        return 0;
    }
    if (n) qsort(v, n, sizeof *v, compare);
    if (out && !freopen(out, "w", stdout)) die(2, "%s: %s", out, strerror(errno));
    for (size_t i = 0, last = 0; i < n; i++) {
        if (unique && i && !compare_keys(v[last], v[i])) continue;
        puts(v[i]); last = i;
    }
    if (finish()) return 2;
    return status ? 2 : 0;
}
