/* Locale, message catalogues, iconv, strfmon, wcsftime, fmtmsg.
 * One locale exists: POSIX, with UTF-8 as its character encoding ("C", "POSIX", "C.UTF-8"). */
#include <errno.h>
#include <fcntl.h>
#include <fmtmsg.h>
#include <iconv.h>
#include <langinfo.h>
#include <locale.h>
#include <limits.h>
#include <monetary.h>
#include <nl_types.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>

static int known_locale(const char *name) {
    return !*name || !strcmp(name, "C") || !strcmp(name, "POSIX") || !strcasecmp(name, "C.UTF-8") || !strcasecmp(name, "C.utf8");
}
char *setlocale(int category, const char *name) {
    static char current[] = "C";
    if (category < 0 || category > 12) { errno = EINVAL; return NULL; }
    if (name && !known_locale(name)) {
        errno = ENOENT;
        return NULL;
    }
    return current;
}
struct lconv *localeconv(void) {
    static char dot[] = ".", none[] = "";
    static struct lconv c = {dot, none, none, none, none, none, none, none, none, none,
        CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX};
    return &c;
}
char *nl_langinfo(nl_item item) {
    static const struct { nl_item item; const char *value; } table[] = {
        {CODESET, "UTF-8"}, {D_T_FMT, "%a %b %e %H:%M:%S %Y"}, {D_FMT, "%m/%d/%y"}, {T_FMT, "%H:%M:%S"}, {T_FMT_AMPM, "%I:%M:%S %p"}, {AM_STR, "AM"}, {PM_STR, "PM"},
        {DAY_1, "Sunday"}, {DAY_2, "Monday"}, {DAY_3, "Tuesday"}, {DAY_4, "Wednesday"}, {DAY_5, "Thursday"}, {DAY_6, "Friday"}, {DAY_7, "Saturday"},
        {ABDAY_1, "Sun"}, {ABDAY_2, "Mon"}, {ABDAY_3, "Tue"}, {ABDAY_4, "Wed"}, {ABDAY_5, "Thu"}, {ABDAY_6, "Fri"}, {ABDAY_7, "Sat"},
        {MON_1, "January"}, {MON_2, "February"}, {MON_3, "March"}, {MON_4, "April"}, {MON_5, "May"}, {MON_6, "June"}, {MON_7, "July"},
        {MON_8, "August"}, {MON_9, "September"}, {MON_10, "October"}, {MON_11, "November"}, {MON_12, "December"},
        {ABMON_1, "Jan"}, {ABMON_2, "Feb"}, {ABMON_3, "Mar"}, {ABMON_4, "Apr"}, {ABMON_5, "May"}, {ABMON_6, "Jun"}, {ABMON_7, "Jul"},
        {ABMON_8, "Aug"}, {ABMON_9, "Sep"}, {ABMON_10, "Oct"}, {ABMON_11, "Nov"}, {ABMON_12, "Dec"},
        {RADIXCHAR, "."}, {THOUSEP, ""}, {YESEXPR, "^[yY]"}, {NOEXPR, "^[nN]"}, {CRNCYSTR, ""},
        {ERA, ""}, {ERA_D_FMT, ""}, {ERA_D_T_FMT, ""}, {ERA_T_FMT, ""}, {ALT_DIGITS, ""}};
    for (size_t i = 0; i < sizeof table / sizeof *table; i++) if (table[i].item == item) return (char *)table[i].value;
    return (char *)"";
}
char *nl_langinfo_l(nl_item item, locale_t l) { (void)l; return nl_langinfo(item); }
/* locale objects carry no data: every one describes the POSIX locale */
static __thread locale_t thread_locale;
locale_t newlocale(int mask, const char *name, locale_t base) {
    if (!name || (mask & ~LC_ALL_MASK)) { errno = EINVAL; return (locale_t)0; }
    if (!known_locale(name)) { errno = ENOENT; return (locale_t)0; }
    return base && base != LC_GLOBAL_LOCALE ? base : (locale_t)calloc(1, sizeof(struct __locale_struct));
}
locale_t duplocale(locale_t l) { (void)l; return (locale_t)calloc(1, sizeof(struct __locale_struct)); }
void freelocale(locale_t l) { if (l && l != LC_GLOBAL_LOCALE) free(l); }
locale_t uselocale(locale_t l) {
    locale_t old = thread_locale ? thread_locale : LC_GLOBAL_LOCALE;
    if (l) thread_locale = l == LC_GLOBAL_LOCALE ? (locale_t)0 : l;
    return old;
}

/* ---- strfmon: POSIX locale (no currency symbol, no grouping, "-" as negative sign) ---- */
static ssize_t vstrfmon(char *restrict s, size_t max, const char *restrict f, va_list ap) {
    size_t o = 0;
#define PUT(c) do { if (o + 1 >= max) { errno = E2BIG; return -1; } s[o++] = (char)(c); } while (0)
    while (*f) {
        if (*f != '%') { PUT(*f); f++; continue; }
        if (*++f == '%') { PUT('%'); f++; continue; }
        int left = 0, paren = 0;
        char fill = ' ';
        for (;; f++) {
            if (*f == '=' && f[1]) fill = *++f;
            else if (*f == '^' || *f == '!' || *f == '+') continue;
            else if (*f == '(') paren = 1;
            else if (*f == '-') left = 1;
            else break;
        }
        long width = 0, lp = -1, rp = -1;
        while (*f >= '0' && *f <= '9') width = width * 10 + *f++ - '0';
        if (*f == '#') { lp = 0; while (*++f >= '0' && *f <= '9') lp = lp * 10 + *f - '0'; }
        if (*f == '.') { rp = 0; while (*++f >= '0' && *f <= '9') rp = rp * 10 + *f - '0'; }
        if (*f != 'i' && *f != 'n') { errno = EINVAL; return -1; }
        f++;
        double v = va_arg(ap, double);
        if (rp < 0) rp = 2;
        if (rp > 100 || width > 10000 || lp > 1000) { errno = E2BIG; return -1; }
        char num[1500], body[2600];
        int neg = v < 0;
        int n = snprintf(num, sizeof num, "%.*f", (int)rp, neg ? -v : v);
        int digits = (int)strcspn(num, ".");
        int k = 0;
        if (neg) body[k++] = paren ? '(' : '-';
        else if (lp >= 0) body[k++] = ' ';
        for (long i = digits; i < lp; i++) body[k++] = fill;
        memcpy(body + k, num, (size_t)n); k += n;
        if (paren && neg) body[k++] = ')';
        if (!left) for (long i = k; i < width; i++) PUT(' ');
        for (int i = 0; i < k; i++) PUT(body[i]);
        if (left) for (long i = k; i < width; i++) PUT(' ');
    }
    if (!max) { errno = E2BIG; return -1; }
    s[o] = 0;
    return (ssize_t)o;
#undef PUT
}
ssize_t strfmon(char *restrict s, size_t max, const char *restrict f, ...) {
    va_list ap; va_start(ap, f);
    ssize_t r = vstrfmon(s, max, f, ap);
    va_end(ap);
    return r;
}
ssize_t strfmon_l(char *restrict s, size_t max, locale_t l, const char *restrict f, ...) {
    (void)l;
    va_list ap; va_start(ap, f);
    ssize_t r = vstrfmon(s, max, f, ap);
    va_end(ap);
    return r;
}

/* wcsftime: format through strftime */
size_t wcsftime(wchar_t *restrict out, size_t max, const wchar_t *restrict f, const struct tm *restrict tm) {
    size_t flen = wcstombs(NULL, f, 0);
    if (flen == (size_t)-1) return 0;
    char *format = malloc(flen + 2), *buf = NULL;
    size_t result = 0;
    if (!format) return 0;
    wcstombs(format, f, flen + 1);
    format[flen] = 'x'; format[flen + 1] = 0;          /* a sentinel tells an empty result from overflow */
    for (size_t cap = 256; cap < (1u << 22); cap *= 2) {
        char *bigger = realloc(buf, cap);
        if (!bigger) break;
        buf = bigger;
        size_t n = strftime(buf, cap, format, tm);
        if (!n) continue;
        buf[n - 1] = 0;
        size_t w = mbstowcs(NULL, buf, 0);
        if (w != (size_t)-1 && w < max) { mbstowcs(out, buf, max); result = w; }
        break;
    }
    free(format); free(buf);
    return result;
}

/* ---- message catalogues, in the format written by the gencat utility:
 * "P17CAT1\0", uint32 count, count * {set, msg, offset} sorted, then NUL-terminated strings ---- */
typedef struct { char *map; size_t size; uint32_t count; const uint32_t *index; } Catalog;
static int cat_open_file(const char *path, Catalog *c) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    struct stat st;
    if (fstat(fd, &st) || st.st_size < 12) { close(fd); errno = EINVAL; return -1; }
    char *m = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (m == MAP_FAILED) return -1;
    uint32_t n;
    memcpy(&n, m + 8, 4);
    if (memcmp(m, "P17CAT1", 8) || n > ((size_t)st.st_size - 12) / 12 || m[st.st_size - 1]) { munmap(m, (size_t)st.st_size); errno = EINVAL; return -1; }
    *c = (Catalog){m, (size_t)st.st_size, n, (const uint32_t *)(const void *)(m + 12)};
    return 0;
}
nl_catd catopen(const char *name, int flag) {
    Catalog *c = malloc(sizeof *c);
    if (!c) return (nl_catd)-1;
    if (strchr(name, '/')) { if (!cat_open_file(name, c)) return (nl_catd)c; free(c); return (nl_catd)-1; }
    const char *lang = flag == NL_CAT_LOCALE ? "C" : getenv("LANG"), *path = getenv("NLSPATH");
    if (!lang || !*lang) lang = "C";
    if (!path) path = "/usr/share/locale/%L/%N:/usr/share/locale/%L/LC_MESSAGES/%N";
    for (const char *p = path;; ) {
        const char *e = strchr(p, ':');
        size_t len = e ? (size_t)(e - p) : strlen(p), o = 0;
        char file[PATH_MAX];
        for (size_t i = 0; i < len && o < sizeof file - 1; i++) {
            const char *sub = NULL;
            char piece[64];
            if (p[i] == '%' && i + 1 < len) {
                char k = p[++i];
                if (k == 'N') sub = name; else if (k == 'L') sub = lang;
                else if (k == 'l') { snprintf(piece, sizeof piece, "%.*s", (int)strcspn(lang, "_.@"), lang); sub = piece; }
                else if (k == 't') { const char *u = strchr(lang, '_'); snprintf(piece, sizeof piece, "%.*s", u ? (int)strcspn(u + 1, ".@") : 0, u ? u + 1 : ""); sub = piece; }
                else if (k == 'c') { const char *u = strchr(lang, '.'); snprintf(piece, sizeof piece, "%.*s", u ? (int)strcspn(u + 1, "@") : 0, u ? u + 1 : ""); sub = piece; }
                else sub = "%";
            }
            if (sub) o += (size_t)snprintf(file + o, sizeof file - o, "%s", sub);
            else file[o++] = p[i];
        }
        if (o >= sizeof file) o = sizeof file - 1;
        file[o] = 0;
        if (!cat_open_file(len ? file : name, c)) return (nl_catd)c;
        if (!e) break;
        p = e + 1;
    }
    free(c);
    errno = ENOENT;
    return (nl_catd)-1;
}
char *catgets(nl_catd d, int set, int msg, const char *fallback) {
    const Catalog *c = (const Catalog *)d;
    if (!c || d == (nl_catd)-1) { errno = EBADF; return (char *)fallback; }
    size_t lo = 0, hi = c->count;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        const uint32_t *e = c->index + 3 * mid;
        if (e[0] < (uint32_t)set || (e[0] == (uint32_t)set && e[1] < (uint32_t)msg)) lo = mid + 1;
        else if (e[0] == (uint32_t)set && e[1] == (uint32_t)msg) return e[2] < c->size ? c->map + e[2] : (char *)fallback;
        else hi = mid;
    }
    errno = ENOMSG;
    return (char *)fallback;
}
int catclose(nl_catd d) {
    Catalog *c = (Catalog *)d;
    if (!c || d == (nl_catd)-1) { errno = EBADF; return -1; }
    munmap(c->map, c->size);
    free(c);
    return 0;
}

/* ---- iconv: UTF-8, UTF-16, UTF-32, ISO-8859-1, US-ASCII ---- */
enum { ASCII = 1, LATIN1, UTF8, UTF16, UTF16BE, UTF16LE, UTF32, UTF32BE, UTF32LE };
typedef struct { int from, to, big, started_in, started_out, ignore; } Conv;
static int codeset(const char *name, int *ignore) {
    static const struct { const char *name; int id; } table[] = {
        {"ASCII", ASCII}, {"USASCII", ASCII}, {"ANSIX3.41968", ASCII}, {"ISO88591", LATIN1}, {"LATIN1", LATIN1}, {"UTF8", UTF8}, {"", UTF8},
        {"UTF16", UTF16}, {"UTF16BE", UTF16BE}, {"UTF16LE", UTF16LE}, {"UTF32", UTF32}, {"UTF32BE", UTF32BE}, {"UTF32LE", UTF32LE}, {"UCS4", UTF32BE}};
    char key[32];
    size_t k = 0;
    const char *slashes = strstr(name, "//");
    if (slashes && !strcasecmp(slashes, "//IGNORE")) *ignore = 1;
    for (const char *p = name; *p && p != slashes && k < sizeof key - 1; p++) if (*p != '-' && *p != '_') key[k++] = (char)(*p >= 'a' && *p <= 'z' ? *p - 32 : *p);
    key[k] = 0;
    for (size_t i = 0; i < sizeof table / sizeof *table; i++) if (!strcmp(key, table[i].name)) return table[i].id;
    return 0;
}
iconv_t iconv_open(const char *to, const char *from) {
    int ignore = 0, dummy = 0, t = codeset(to, &ignore), f = codeset(from, &dummy);
    Conv *c = t && f ? calloc(1, sizeof *c) : NULL;
    if (!c) { if (!t || !f) errno = EINVAL; return (iconv_t)-1; }
    *c = (Conv){f, t, 0, 0, 0, ignore};
    c->big = 0;
    return (iconv_t)c;
}
int iconv_close(iconv_t d) { free(d); return 0; }
static uint32_t read_units(const unsigned char *p, int n, int big) { uint32_t v = 0; for (int i = 0; i < n; i++) v |= (uint32_t)p[big ? n - 1 - i : i] << (8 * i); return v; }
/* returns bytes used, 0 if incomplete, -1 if invalid */
static int decode(int code, int big, const unsigned char *p, size_t n, uint32_t *out) {
    switch (code) {
    case ASCII: if (p[0] > 127) return -1; *out = p[0]; return 1;
    case LATIN1: *out = p[0]; return 1;
    case UTF8: {
        int len = p[0] < 0x80 ? 1 : p[0] >= 0xc2 && p[0] < 0xe0 ? 2 : (p[0] & 0xf0) == 0xe0 ? 3 : p[0] >= 0xf0 && p[0] <= 0xf4 ? 4 : -1;
        if (len < 0) return -1;
        uint32_t c = len == 1 ? p[0] : p[0] & (0x7f >> len);
        for (int i = 1; i < len; i++) {
            if ((size_t)i >= n) return 0;
            if ((p[i] & 0xc0) != 0x80) return -1;
            c = c << 6 | (p[i] & 0x3f);
        }
        if ((len == 3 && (c < 0x800 || (c >= 0xd800 && c < 0xe000))) || (len == 4 && (c < 0x10000 || c > 0x10ffff))) return -1;
        *out = c; return len;
    }
    case UTF16: case UTF16BE: case UTF16LE: {
        if (n < 2) return 0;
        uint32_t a = read_units(p, 2, big);
        if (a >= 0xdc00 && a < 0xe000) return -1;
        if (a >= 0xd800 && a < 0xdc00) {
            if (n < 4) return 0;
            uint32_t b = read_units(p + 2, 2, big);
            if (b < 0xdc00 || b >= 0xe000) return -1;
            *out = 0x10000 + ((a - 0xd800) << 10) + (b - 0xdc00); return 4;
        }
        *out = a; return 2;
    }
    default: {
        if (n < 4) return 0;
        uint32_t c = read_units(p, 4, big);
        if (c > 0x10ffff || (c >= 0xd800 && c < 0xe000)) return -1;
        *out = c; return 4;
    }
    }
}
static void write_units(unsigned char *p, uint32_t v, int n, int big) { for (int i = 0; i < n; i++) p[big ? n - 1 - i : i] = (unsigned char)(v >> (8 * i)); }
/* returns bytes written into buf, or -1 if the character cannot be represented */
static int encode(int code, int big, uint32_t c, unsigned char *buf) {
    switch (code) {
    case ASCII: if (c > 127) return -1; buf[0] = (unsigned char)c; return 1;
    case LATIN1: if (c > 255) return -1; buf[0] = (unsigned char)c; return 1;
    case UTF8:
        if (c < 0x80) { buf[0] = (unsigned char)c; return 1; }
        if (c < 0x800) { buf[0] = (unsigned char)(0xc0 | c >> 6); buf[1] = (unsigned char)(0x80 | (c & 63)); return 2; }
        if (c < 0x10000) { buf[0] = (unsigned char)(0xe0 | c >> 12); buf[1] = (unsigned char)(0x80 | ((c >> 6) & 63)); buf[2] = (unsigned char)(0x80 | (c & 63)); return 3; }
        buf[0] = (unsigned char)(0xf0 | c >> 18); buf[1] = (unsigned char)(0x80 | ((c >> 12) & 63)); buf[2] = (unsigned char)(0x80 | ((c >> 6) & 63)); buf[3] = (unsigned char)(0x80 | (c & 63)); return 4;
    case UTF16: case UTF16BE: case UTF16LE:
        if (c < 0x10000) { write_units(buf, c, 2, big); return 2; }
        write_units(buf, 0xd800 + ((c - 0x10000) >> 10), 2, big); write_units(buf + 2, 0xdc00 + ((c - 0x10000) & 0x3ff), 2, big); return 4;
    default: write_units(buf, c, 4, big); return 4;
    }
}
size_t iconv(iconv_t d, char **restrict in, size_t *restrict inleft, char **restrict out, size_t *restrict outleft) {
    Conv *c = (Conv *)d;
    if (!in || !*in) { c->started_in = c->started_out = c->big = 0; return 0; }
    size_t irreversible = 0;
    int skipped = 0;
    while (*inleft) {
        const unsigned char *p = (const unsigned char *)*in;
        int big_in = c->from == UTF16BE || c->from == UTF32BE || ((c->from == UTF16 || c->from == UTF32) && c->big);
        if (!c->started_in && (c->from == UTF16 || c->from == UTF32)) {     /* byte order mark; little endian without one, as written here */
            int w = c->from == UTF16 ? 2 : 4;
            if (*inleft < (size_t)w) { errno = EINVAL; return (size_t)-1; }
            c->started_in = 1;
            if (read_units(p, w, 0) == 0xfeff) { c->big = 0; *in += w; *inleft -= (size_t)w; continue; }
            if (read_units(p, w, 1) == 0xfeff) { c->big = 1; *in += w; *inleft -= (size_t)w; continue; }
            continue;
        }
        uint32_t ch;
        int used = decode(c->from, big_in, p, *inleft, &ch);
        if (used == 0) { errno = EINVAL; return (size_t)-1; }
        if (used < 0) {
            if (c->ignore) { (*in)++; (*inleft)--; skipped = 1; continue; }
            errno = EILSEQ; return (size_t)-1;
        }
        unsigned char buf[12];
        int n = 0, big_out = c->to == UTF16BE || c->to == UTF32BE;
        if (!c->started_out && (c->to == UTF16 || c->to == UTF32)) n = encode(c->to, 0, 0xfeff, buf);
        int m = encode(c->to, big_out, ch, buf + n);
        if (m < 0) {
            if (!*outleft) { errno = E2BIG; return (size_t)-1; }
            if (c->ignore) { *in += used; *inleft -= (size_t)used; skipped = 1; continue; }
            errno = EILSEQ; return (size_t)-1;
        }
        n += m;
        if ((size_t)n > *outleft) { errno = E2BIG; return (size_t)-1; }
        memcpy(*out, buf, (size_t)n);
        c->started_out = 1;
        *out += n; *outleft -= (size_t)n; *in += used; *inleft -= (size_t)used;
    }
    if (skipped) { errno = EILSEQ; return (size_t)-1; }
    return irreversible;
}

/* ---- fmtmsg ---- */
int fmtmsg(long class, const char *label, int severity, const char *text, const char *action, const char *tag) {
    static const char *const levels[] = {"", "HALT", "ERROR", "WARNING", "INFO"};
    if (severity < 0 || severity > 4) return MM_NOTOK;
    if (label) {
        const char *colon = strchr(label, ':');
        if (!colon || colon - label > 10 || strlen(colon + 1) > 14) return MM_NOTOK;
    }
    char msg[2048];
    const char *verb = getenv("MSGVERB");
    int show = 31;                                     /* label severity text action tag */
    if (verb && *verb) {
        static const char *const words[] = {"label", "severity", "text", "action", "tag"};
        int mask = 0;
        for (const char *p = verb;; ) {
            size_t l = strcspn(p, ":");
            int k = 0;
            while (k < 5 && !(strlen(words[k]) == l && !strncmp(p, words[k], l))) k++;
            if (k == 5) { mask = 31; break; }          /* unknown keyword: show everything */
            mask |= 1 << k;
            if (!p[l]) break;
            p += l + 1;
        }
        show = mask;
    }
    int rc = 0;
    for (int dest = 0; dest < 2; dest++) {
        long bit = dest ? MM_CONSOLE : MM_PRINT;
        if (!(class & bit)) continue;
        int s = dest ? 31 : show, o = 0, n = (int)sizeof msg;
        const char *sev = levels[severity];
        if ((s & 1) && label) o += snprintf(msg + o, (size_t)(n - o), "%s: ", label);
        if ((s & 2) && *sev) o += snprintf(msg + o, (size_t)(n - o), "%s: ", sev);
        if ((s & 4) && text && o < n) o += snprintf(msg + o, (size_t)(n - o), "%s", text);
        if (((s & 8) && action) || ((s & 16) && tag)) {
            if (o && o < n) o += snprintf(msg + o, (size_t)(n - o), "\n");
            if ((s & 8) && action && o < n) o += snprintf(msg + o, (size_t)(n - o), "TO FIX: %s%s", action, (s & 16) && tag ? "  " : "");
            if ((s & 16) && tag && o < n) o += snprintf(msg + o, (size_t)(n - o), "%s", tag);
        }
        if (o >= n - 1) o = n - 2;
        msg[o++] = '\n';
        if (!dest) { if (write(2, msg, (size_t)o) != o) rc |= 1; }
        else {
            int fd = open("/dev/console", O_WRONLY | O_NOCTTY | O_CLOEXEC);
            if (fd < 0 || write(fd, msg, (size_t)o) != o) rc |= 2;
            if (fd >= 0) close(fd);
        }
    }
    if (!rc) return MM_OK;
    int want = !!(class & MM_PRINT) + !!(class & MM_CONSOLE);
    if (want == (rc & 1) + (rc >> 1)) return MM_NOTOK;
    return rc & 1 ? MM_NOMSG : MM_NOCON;
}
