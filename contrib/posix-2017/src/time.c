/* <time.h>. Time zones come from TZ in the POSIX "std offset[dst[offset][,rule]]" form;
 * zoneinfo files (e.g. TZ=Europe/Paris) are not read and are treated as UTC. */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <wchar.h>

char *tzname[2] = {"UTC", "UTC"};
long timezone; int daylight;

typedef struct { char mode; int m, n, d; long time; } Rule;
static struct { char std[16], dst[16]; long off, dstoff; Rule start, end; int hasdst; } tz;

static const char *zname(const char *p, char *out) {
    size_t n = 0;
    if (*p == '<') {
        for (p++; *p && *p != '>'; p++) if (n < 15) out[n++] = *p;
        if (*p) p++;
    } else for (; isalpha((unsigned char)*p); p++) if (n < 15) out[n++] = *p;
    out[n] = 0;
    return p;
}
static const char *hms(const char *p, long *out) {
    int neg = 0; long v = 0, unit = 3600;
    if (*p == '+' || *p == '-') neg = *p++ == '-';
    for (; unit; unit /= 60) {
        long x = 0;
        while (isdigit((unsigned char)*p)) x = x * 10 + *p++ - '0';
        v += x * unit;
        if (*p != ':') break;
        p++;
    }
    *out = neg ? -v : v;
    return p;
}
static const char *rule(const char *p, Rule *r) {
    r->time = 7200;
    if (*p == 'M') {
        r->mode = 'M'; r->m = (int)strtol(p + 1, (char **)&p, 10);
        if (*p == '.') r->n = (int)strtol(p + 1, (char **)&p, 10);
        if (*p == '.') r->d = (int)strtol(p + 1, (char **)&p, 10);
    } else if (*p == 'J') { r->mode = 'J'; r->d = (int)strtol(p + 1, (char **)&p, 10); }
    else { r->mode = 'n'; r->d = (int)strtol(p, (char **)&p, 10); }
    if (*p == '/') p = hms(p + 1, &r->time);
    return p;
}
void tzset(void) {
    const char *p = getenv("TZ");
    memset(&tz, 0, sizeof tz);
    strcpy(tz.std, "UTC");
    /* a '/' before the first ',' means a zoneinfo name such as Europe/Paris */
    if (p && *p && *p != ':' && !memchr(p, '/', strcspn(p, ","))) {
        const char *q = zname(p, tz.std);
        if (q != p && *q) {
            q = hms(q, &tz.off);
            if (*q) {
                q = zname(q, tz.dst);
                if (tz.dst[0]) {
                    tz.hasdst = 1; tz.dstoff = tz.off - 3600;
                    if (*q && *q != ',') q = hms(q, &tz.dstoff);
                    tz.start = (Rule){'M', 3, 2, 0, 7200}; tz.end = (Rule){'M', 11, 1, 0, 7200};
                    if (*q == ',') { q = rule(q + 1, &tz.start); if (*q == ',') rule(q + 1, &tz.end); }
                }
            }
        }
    }
    tzname[0] = tz.std; tzname[1] = tz.hasdst ? tz.dst : tz.std;
    timezone = tz.off; daylight = tz.hasdst;
}

static int leap(long long y) { return !(y % 4) && (y % 100 || !(y % 400)); }
static const int cum[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365};
/* days from 1970-01-01 to y-m-d (proleptic Gregorian, m 1..12) */
static long long days(long long y, int m, long long d) {
    y -= m <= 2;
    long long era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400;
    long long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}
static int split(long long t, struct tm *r) {
    long long d = t / 86400, s = t % 86400;
    if (s < 0) s += 86400, d--;
    long long z = d + 719468, era = (z >= 0 ? z : z - 146096) / 146097, doe = z - era * 146097;
    long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = yoe + era * 400, doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long long mp = (5 * doy + 2) / 153;
    int m = (int)(mp < 10 ? mp + 3 : mp - 9);
    y += m <= 2;
    if (y - 1900 > INT_MAX || y - 1900 < INT_MIN) { errno = EOVERFLOW; return -1; }
    r->tm_year = (int)(y - 1900); r->tm_mon = m - 1; r->tm_mday = (int)(doy - (153 * mp + 2) / 5 + 1);
    r->tm_hour = (int)(s / 3600); r->tm_min = (int)(s / 60 % 60); r->tm_sec = (int)(s % 60);
    r->tm_wday = (int)((d % 7 + 11) % 7);
    r->tm_yday = cum[m - 1] + r->tm_mday - 1 + (m > 2 && leap(y));
    return 0;
}
/* UTC instant at which a DST rule fires in year y, given the offset in force before it */
static long long transition(const Rule *r, long long y, long off) {
    long long day = days(y, 1, 1);
    if (r->mode == 'J') day += r->d - 1 + (leap(y) && r->d >= 60);
    else if (r->mode == 'n') day += r->d;
    else {
        long long first = days(y, r->m, 1);
        int wd = (int)((first % 7 + 11) % 7);
        int len = cum[r->m] - cum[r->m - 1] + (r->m == 2 && leap(y));
        int md = 1 + (r->d - wd + 7) % 7 + (r->n - 1) * 7;
        while (md > len) md -= 7;
        day = first + md - 1;
    }
    return day * 86400 + r->time + off;
}
static int isdst(long long t) {
    if (!tz.hasdst) return 0;
    struct tm u;
    if (split(t - tz.off, &u)) return 0;
    long long y = u.tm_year + 1900LL;
    long long a = transition(&tz.start, y, tz.off), b = transition(&tz.end, y, tz.dstoff);
    return a < b ? t >= a && t < b : !(t >= b && t < a);
}

struct tm *gmtime_r(const time_t *restrict t, struct tm *restrict r) {
    if (split(*t, r)) return NULL;
    r->tm_isdst = 0; r->tm_gmtoff = 0; r->tm_zone = "UTC";
    return r;
}
struct tm *localtime_r(const time_t *restrict t, struct tm *restrict r) {
    tzset();
    int dst = isdst(*t);
    long off = dst ? tz.dstoff : tz.off;
    if (split((long long)*t - off, r)) return NULL;
    r->tm_isdst = dst; r->tm_gmtoff = -off; r->tm_zone = tzname[dst];
    return r;
}
static struct tm shared;
struct tm *gmtime(const time_t *t) { return gmtime_r(t, &shared); }
struct tm *localtime(const time_t *t) { return localtime_r(t, &shared); }

time_t mktime(struct tm *tm) {
    tzset();
    long long y = tm->tm_year + 1900LL, m = tm->tm_mon;
    y += m / 12; m %= 12;
    if (m < 0) m += 12, y--;
    long long local = (days(y, (int)m + 1, 1) + tm->tm_mday - 1) * 86400 +
                      tm->tm_hour * 3600LL + tm->tm_min * 60LL + tm->tm_sec;
    long long t = local + tz.off;
    if (tz.hasdst) {
        long long asdst = local + tz.dstoff;
        if (tm->tm_isdst > 0) t = asdst;
        else if (tm->tm_isdst < 0 && isdst(asdst)) t = asdst;
    }
    time_t tt = (time_t)t;
    if (!localtime_r(&tt, tm)) return (time_t)-1;
    return tt;
}
double difftime(time_t a, time_t b) { return (double)a - (double)b; }

static const char *const wdays[] = {"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
static const char *const months[] = {"January","February","March","April","May","June","July","August","September","October","November","December"};

char *asctime_r(const struct tm *restrict t, char *restrict buf) {
    if ((unsigned)t->tm_wday > 6 || (unsigned)t->tm_mon > 11 || t->tm_year > 8099 || t->tm_year < -2899) { errno = EOVERFLOW; return NULL; }
    snprintf(buf, 26, "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n", wdays[t->tm_wday], months[t->tm_mon],
             t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec, 1900 + t->tm_year);
    return buf;
}
static char ascbuf[26];
char *asctime(const struct tm *t) { return asctime_r(t, ascbuf); }
char *ctime_r(const time_t *t, char *buf) { struct tm tm; return localtime_r(t, &tm) ? asctime_r(&tm, buf) : NULL; }
char *ctime(const time_t *t) { return ctime_r(t, ascbuf); }

/* ISO 8601 week number and week-based year offset */
static int isoweek(const struct tm *t, int *yadj) {
    long long y = t->tm_year + 1900LL;
    int mon = (t->tm_wday + 6) % 7, wk = (t->tm_yday + 10 - mon) / 7;
    *yadj = 0;
    int jan1 = ((mon - t->tm_yday % 7) + 7) % 7;       /* weekday of Jan 1, Monday = 0 */
    if (wk < 1) {
        *yadj = -1;
        int plen = 365 + leap(y - 1), pjan1 = ((jan1 - plen % 7) + 7) % 7;
        return pjan1 == 3 || (leap(y - 1) && pjan1 == 2) ? 53 : 52;
    }
    if (wk == 53 && !(jan1 == 3 || (leap(y) && jan1 == 2))) { *yadj = 1; return 1; }
    return wk;
}

typedef struct { char *s; size_t n, max; } Out;
static void put(Out *o, const char *p, size_t n) { for (size_t i = 0; i < n; i++, o->n++) if (o->n < o->max) o->s[o->n] = p[i]; }
static void fmt(Out *o, const char *f, const struct tm *t);
static void num(Out *o, long long v, int width, char padc) {
    char b[24];
    int n = snprintf(b, sizeof b, padc == '0' ? "%0*lld" : "%*lld", width, v);
    put(o, b, (size_t)n);
}
static void name(Out *o, const char *const *tab, int i, int max, int abbrev) {
    const char *s = i >= 0 && i < max ? tab[i] : "?";
    put(o, s, abbrev && strlen(s) > 3 ? 3 : strlen(s));
}
static void fmt(Out *o, const char *f, const struct tm *t) {
    long long year = t->tm_year + 1900LL;
    for (; *f; f++) {
        if (*f != '%') { put(o, f, 1); continue; }
        char flag = 0; int width = 0;
        f++;
        if (*f == '0' || *f == '+') flag = *f++;
        while (isdigit((unsigned char)*f)) width = width * 10 + *f++ - '0';
        if (*f == 'E' || *f == 'O') f++;
        int adj;
        switch (*f) {
        case 'a': name(o, wdays, t->tm_wday, 7, 1); break;
        case 'A': name(o, wdays, t->tm_wday, 7, 0); break;
        case 'b': case 'h': name(o, months, t->tm_mon, 12, 1); break;
        case 'B': name(o, months, t->tm_mon, 12, 0); break;
        case 'c': fmt(o, "%a %b %e %H:%M:%S %Y", t); break;
        case 'C': num(o, year / 100, width > 2 ? width : 2, '0'); break;
        case 'd': num(o, t->tm_mday, 2, '0'); break;
        case 'D': case 'x': fmt(o, "%m/%d/%y", t); break;
        case 'e': num(o, t->tm_mday, 2, ' '); break;
        case 'F': fmt(o, "%Y-%m-%d", t); break;
        case 'g': isoweek(t, &adj); num(o, ((year + adj) % 100 + 100) % 100, 2, '0'); break;
        case 'G': isoweek(t, &adj); num(o, year + adj, width, '0'); break;
        case 'H': num(o, t->tm_hour, 2, '0'); break;
        case 'I': num(o, (t->tm_hour + 11) % 12 + 1, 2, '0'); break;
        case 'j': num(o, t->tm_yday + 1, 3, '0'); break;
        case 'm': num(o, t->tm_mon + 1, 2, '0'); break;
        case 'M': num(o, t->tm_min, 2, '0'); break;
        case 'n': put(o, "\n", 1); break;
        case 'p': put(o, t->tm_hour < 12 ? "AM" : "PM", 2); break;
        case 'r': fmt(o, "%I:%M:%S %p", t); break;
        case 'R': fmt(o, "%H:%M", t); break;
        case 'S': num(o, t->tm_sec, 2, '0'); break;
        case 't': put(o, "\t", 1); break;
        case 'T': case 'X': fmt(o, "%H:%M:%S", t); break;
        case 'u': num(o, (t->tm_wday + 6) % 7 + 1, 1, '0'); break;
        case 'U': num(o, (t->tm_yday + 7 - t->tm_wday) / 7, 2, '0'); break;
        case 'V': num(o, isoweek(t, &adj), 2, '0'); break;
        case 'w': num(o, t->tm_wday, 1, '0'); break;
        case 'W': num(o, (t->tm_yday + 7 - (t->tm_wday + 6) % 7) / 7, 2, '0'); break;
        case 'y': num(o, (year % 100 + 100) % 100, 2, '0'); break;
        case 'Y':
            if (flag == '+' && year > 9999) put(o, "+", 1), width--;
            num(o, year, width, '0'); break;
        case 'z': {
            if (t->tm_isdst < 0) break;
            long off = t->tm_gmtoff, a = off < 0 ? -off : off;
            put(o, off < 0 ? "-" : "+", 1); num(o, a / 3600 * 100 + a / 60 % 60, 4, '0');
            break;
        }
        case 'Z': if (t->tm_isdst >= 0 && t->tm_zone) put(o, t->tm_zone, strlen(t->tm_zone)); break;
        case '%': put(o, "%", 1); break;
        case 0: return;
        default: put(o, "%", 1); put(o, f, 1);
        }
    }
}
size_t strftime(char *restrict s, size_t max, const char *restrict f, const struct tm *restrict t) {
    Out o = {s, 0, max};
    fmt(&o, f, t);
    if (o.n >= max) return 0;
    s[o.n] = 0;
    return o.n;
}
size_t strftime_l(char *restrict s, size_t max, const char *restrict f, const struct tm *restrict t, locale_t l) {
    (void)l; return strftime(s, max, f, t);
}

/* ---- strptime ---- */
static const char *getnum(const char *s, int maxd, int lo, int hi, int *out) {
    int v = 0, n = 0, neg = 0;
    while (isspace((unsigned char)*s)) s++;
    if (lo < 0 && (*s == '-' || *s == '+')) neg = *s++ == '-';
    for (; n < maxd && isdigit((unsigned char)*s); n++) v = v * 10 + *s++ - '0';
    if (neg) v = -v;
    if (!n || v < lo || v > hi) return NULL;
    *out = v;
    return s;
}
static const char *getname(const char *s, const char *const *tab, int n, int *out) {
    for (int full = 1; full >= 0; full--)
        for (int i = 0; i < n; i++) {
            size_t len = full ? strlen(tab[i]) : 3;
            if (!strncasecmp(s, tab[i], len)) { *out = i; return s + len; }
        }
    return NULL;
}
char *strptime(const char *restrict s, const char *restrict f, struct tm *restrict t) {
    int century = -1, yy = -1, v;
    for (; *f && s; f++) {
        if (isspace((unsigned char)*f)) { while (isspace((unsigned char)*s)) s++; continue; }
        if (*f != '%') { if (*s++ != *f) return NULL; continue; }
        f++;
        while (*f == '0' || *f == '+' || isdigit((unsigned char)*f)) f++;
        if (*f == 'E' || *f == 'O') f++;
        const char *sub = NULL;
        switch (*f) {
        case 'a': case 'A': s = getname(s, wdays, 7, &t->tm_wday); break;
        case 'b': case 'B': case 'h': s = getname(s, months, 12, &t->tm_mon); break;
        case 'c': sub = "%a %b %e %H:%M:%S %Y"; break;
        case 'C': s = getnum(s, 2, 0, 99, &century); break;
        case 'd': case 'e': s = getnum(s, 2, 1, 31, &t->tm_mday); break;
        case 'D': case 'x': sub = "%m/%d/%y"; break;
        case 'F': sub = "%Y-%m-%d"; break;
        case 'H': s = getnum(s, 2, 0, 23, &t->tm_hour); break;
        case 'I': if ((s = getnum(s, 2, 1, 12, &v))) t->tm_hour = v % 12; break;
        case 'j': if ((s = getnum(s, 3, 1, 366, &v))) t->tm_yday = v - 1; break;
        case 'm': if ((s = getnum(s, 2, 1, 12, &v))) t->tm_mon = v - 1; break;
        case 'M': s = getnum(s, 2, 0, 59, &t->tm_min); break;
        case 'n': case 't': while (isspace((unsigned char)*s)) s++; break;
        case 'p':
            if (!strncasecmp(s, "PM", 2)) { if (t->tm_hour < 12) t->tm_hour += 12; s += 2; }
            else if (!strncasecmp(s, "AM", 2)) s += 2;
            else return NULL;
            break;
        case 'r': sub = "%I:%M:%S %p"; break;
        case 'R': sub = "%H:%M"; break;
        case 'S': s = getnum(s, 2, 0, 60, &t->tm_sec); break;
        case 'T': case 'X': sub = "%H:%M:%S"; break;
        case 'U': case 'W': case 'V': s = getnum(s, 2, 0, 53, &v); break;
        case 'w': s = getnum(s, 1, 0, 6, &t->tm_wday); break;
        case 'y': s = getnum(s, 2, 0, 99, &yy); break;
        case 'Y': if ((s = getnum(s, 4, 0, 9999, &v))) t->tm_year = v - 1900, century = yy = -1; break;
        case '%': if (*s++ != '%') return NULL; break;
        default: return NULL;
        }
        if (sub) s = strptime(s, sub, t);
    }
    if (!s) return NULL;
    if (yy >= 0) t->tm_year = century >= 0 ? century * 100 + yy - 1900 : yy < 69 ? yy + 100 : yy;
    else if (century >= 0) t->tm_year = century * 100 - 1900;
    return (char *)s;
}

int getdate_err;
struct tm *getdate(const char *str) {
    static struct tm result;
    const char *file = getenv("DATEMSK");
    if (!file || !*file) { getdate_err = 1; return NULL; }
    FILE *f = fopen(file, "r");
    if (!f) { getdate_err = 2; return NULL; }
    char line[256];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\n")] = 0;
        struct tm t; time_t now = time(NULL); localtime_r(&now, &t);
        t.tm_hour = t.tm_min = t.tm_sec = 0; t.tm_isdst = -1;
        const char *end = strptime(str, line, &t);
        if (end && !*end) {
            fclose(f);
            if (mktime(&t) == (time_t)-1) { getdate_err = 8; return NULL; }
            result = t;
            return &result;
        }
    }
    int bad = ferror(f);
    fclose(f);
    getdate_err = bad ? 5 : 7;
    return NULL;
}
