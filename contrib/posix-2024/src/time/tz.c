/* Time zones: TZif files and POSIX TZ strings. */
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "px_time.h"
#include "civil.h"
#include "tz.h"

char *px_tzname[2] = {"UTC", "UTC"};
long px_timezone;
int px_daylight;

enum { MAX_NAMES = 512 };

struct when {                       /* one end of the daylight saving period */
    char kind;                      /* 'J', 'n' or 'M' */
    int day, week, month;
    long time;                      /* seconds after local midnight */
};

struct rule {
    long std, dst;                  /* seconds east of UTC */
    int has_dst;
    const char *std_name, *dst_name;
    struct when start, end;
};

static struct {
    int count, types;
    long long *at;
    unsigned char *index;
    struct px_offset type[256];
    struct rule rule;
    int has_rule;
} zone;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static char loaded_tz[PATH_MAX];
static int loaded;

/* Abbreviations are kept for the life of the program, as tm_zone points to them. */
static const char *intern(const char *s, size_t n)
{
    static char pool[MAX_NAMES][16];
    static int used;

    if (n > 15)
        n = 15;
    for (int i = 0; i < used; i++)
        if (strlen(pool[i]) == n && memcmp(pool[i], s, n) == 0)
            return pool[i];
    if (used == MAX_NAMES)
        return "?";
    memcpy(pool[used], s, n);
    return pool[used++];
}

static const char *parse_name(const char **p)
{
    const char *s = *p, *start = s;
    size_t n;

    if (*s == '<') {
        start = ++s;
        while (*s != '\0' && *s != '>')
            s++;
        if (*s != '>')
            return NULL;
        n = (size_t)(s - start);
        s++;
    } else {
        while ((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z'))
            s++;
        n = (size_t)(s - start);
    }
    if (n < 3)
        return NULL;
    *p = s;
    return intern(start, n);
}

static int parse_number(const char **p, int max)
{
    const char *s = *p;
    int v = 0;

    if (*s < '0' || *s > '9')
        return -1;
    while (*s >= '0' && *s <= '9' && v <= max)
        v = v * 10 + *s++ - '0';
    *p = s;
    return v <= max ? v : -1;
}

/* [+-]hh[:mm[:ss]] as seconds */
static int parse_time(const char **p, long *out)
{
    int sign = 1, h, m = 0, s = 0;

    if (**p == '+' || **p == '-')
        sign = *(*p)++ == '-' ? -1 : 1;
    h = parse_number(p, 167);
    if (h < 0)
        return -1;
    if (**p == ':') {
        ++*p;
        m = parse_number(p, 59);
        if (m >= 0 && **p == ':') {
            ++*p;
            s = parse_number(p, 59);
        }
    }
    if (m < 0 || s < 0)
        return -1;
    *out = sign * (h * 3600L + m * 60 + s);
    return 0;
}

static int parse_when(const char **p, struct when *w)
{
    if (**p == 'J') {
        ++*p;
        w->kind = 'J';
        w->day = parse_number(p, 365);
        if (w->day < 1)
            return -1;
    } else if (**p == 'M') {
        ++*p;
        w->kind = 'M';
        w->month = parse_number(p, 12);
        if (w->month < 1 || *(*p)++ != '.')
            return -1;
        w->week = parse_number(p, 5);
        if (w->week < 1 || *(*p)++ != '.')
            return -1;
        w->day = parse_number(p, 6);
        if (w->day < 0)
            return -1;
    } else {
        w->kind = 'n';
        w->day = parse_number(p, 365);
        if (w->day < 0)
            return -1;
    }
    w->time = 7200;
    if (**p == '/') {
        ++*p;
        return parse_time(p, &w->time);
    }
    return 0;
}

static int parse_rule(const char *s, struct rule *r)
{
    long off;

    memset(r, 0, sizeof *r);
    r->std_name = parse_name(&s);
    if (r->std_name == NULL || parse_time(&s, &off) != 0)
        return -1;
    r->std = -off;                          /* TZ counts west of Greenwich */
    if (*s == '\0')
        return 0;
    r->dst_name = parse_name(&s);
    if (r->dst_name == NULL)
        return -1;
    r->has_dst = 1;
    r->dst = r->std + 3600;
    if (*s != '\0' && *s != ',') {
        if (parse_time(&s, &off) != 0)
            return -1;
        r->dst = -off;
    }
    if (*s == '\0')                         /* default: the current US rules */
        s = ",M3.2.0,M11.1.0";
    if (*s++ != ',' || parse_when(&s, &r->start) != 0)
        return -1;
    if (*s++ != ',' || parse_when(&s, &r->end) != 0 || *s != '\0')
        return -1;
    return 0;
}

static int leap(long long y)
{
    return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0);
}

/* The instant of a transition in a year, given the offset in effect before it. */
static long long transition(const struct when *w, long long year, long before)
{
    long long day = px_days_from_civil(year, 1, 1);

    if (w->kind == 'J') {
        day += w->day - 1 + (leap(year) && w->day >= 60);
    } else if (w->kind == 'n') {
        day += w->day;
    } else {
        long long first = px_days_from_civil(year, w->month, 1);
        long long next = w->month == 12 ? px_days_from_civil(year + 1, 1, 1)
                                        : px_days_from_civil(year, w->month + 1, 1);
        int weekday = (int)(((first + 4) % 7 + 7) % 7);

        day = first + (w->day - weekday + 7) % 7 + (w->week - 1) * 7;
        if (day >= next)
            day -= 7;
    }
    return day * 86400 + w->time - before;
}

static struct px_offset rule_at(const struct rule *r, long long t)
{
    struct px_offset std = {r->std, 0, r->std_name}, dst = {r->dst, 1, r->dst_name};
    long long days, year, start, end;
    int in;

    if (!r->has_dst)
        return std;
    days = (t + r->std) / 86400 - ((t + r->std) % 86400 < 0);
    year = 1970 + days / 366;
    while (px_days_from_civil(year + 1, 1, 1) <= days)
        year++;
    while (px_days_from_civil(year, 1, 1) > days)
        year--;
    start = transition(&r->start, year, r->std);
    end = transition(&r->end, year, r->dst);
    in = start < end ? t >= start && t < end : t >= start || t < end;
    return in ? dst : std;
}

/* ---- TZif files (RFC 8536) ---- */

static long long big_endian(const unsigned char *p, int n)
{
    uint64_t v = 0;

    for (int i = 0; i < n; i++)
        v = v << 8 | p[i];
    return n == 4 ? (long long)(int32_t)v : (long long)v;
}

struct header {
    long isut, isstd, leaps, times, types, chars;
};

static int read_header(const unsigned char *p, size_t size, struct header *h)
{
    long *field[] = {&h->isut, &h->isstd, &h->leaps, &h->times, &h->types, &h->chars};

    if (size < 44 || memcmp(p, "TZif", 4) != 0)
        return -1;
    for (int i = 0; i < 6; i++) {
        *field[i] = (long)big_endian(p + 20 + 4 * i, 4);
        if (*field[i] < 0 || *field[i] > 100000)
            return -1;
    }
    return 0;
}

static size_t block_size(const struct header *h, int width)
{
    return (size_t)(h->times * (width + 1) + h->types * 6 + h->chars
                    + h->leaps * (width + 4) + h->isstd + h->isut);
}

static int parse_tzif(const unsigned char *data, size_t size)
{
    struct header h;
    const unsigned char *p, *types, *chars;
    int width = 4;

    if (read_header(data, size, &h) != 0 || 44 + block_size(&h, 4) > size)
        return -1;
    p = data;
    if (data[4] >= '2') {               /* skip to the 64-bit block */
        p = data + 44 + block_size(&h, 4);
        width = 8;
        if (read_header(p, size - (size_t)(p - data), &h) != 0
            || 44 + block_size(&h, 8) > size - (size_t)(p - data))
            return -1;
    }
    if (h.types < 1 || h.types > 256)
        return -1;
    p += 44;
    zone.at = malloc((size_t)(h.times + 1) * sizeof *zone.at);
    zone.index = malloc((size_t)h.times + 1);
    if (zone.at == NULL || zone.index == NULL)
        return -1;
    for (long i = 0; i < h.times; i++) {
        zone.at[i] = big_endian(p + i * width, width);
        zone.index[i] = p[h.times * width + i];
        if (zone.index[i] >= h.types)
            return -1;
    }
    types = p + h.times * (width + 1);
    chars = types + h.types * 6;
    for (long i = 0; i < h.types; i++) {
        const unsigned char *t = types + 6 * i;
        long at = t[5];

        if (at >= h.chars)
            return -1;
        zone.type[i].gmtoff = (long)big_endian(t, 4);
        zone.type[i].isdst = t[4] != 0;
        zone.type[i].name = intern((const char *)chars + at, strnlen((const char *)chars + at, (size_t)(h.chars - at)));
    }
    zone.count = (int)h.times;
    zone.types = (int)h.types;
    if (width == 8) {                   /* footer: "\nTZ string\n" */
        const unsigned char *foot = p + block_size(&h, 8), *end = data + size;

        if (foot < end && *foot++ == '\n') {
            const unsigned char *nl = memchr(foot, '\n', (size_t)(end - foot));
            char text[128];

            if (nl != NULL && nl > foot && (size_t)(nl - foot) < sizeof text) {
                memcpy(text, foot, (size_t)(nl - foot));
                text[nl - foot] = '\0';
                zone.has_rule = parse_rule(text, &zone.rule) == 0;
            }
        }
    }
    return 0;
}

static void release(void)
{
    free(zone.at);
    free(zone.index);
    memset(&zone, 0, sizeof zone);
}

static int load_file(const char *name)
{
    char path[PATH_MAX];
    unsigned char *data;
    size_t size;
    FILE *f;
    int r = -1;

    if (name[0] == '/')
        snprintf(path, sizeof path, "%s", name);
    else if (strstr(name, "..") != NULL)
        return -1;
    else
        snprintf(path, sizeof path, "/usr/share/zoneinfo/%s", name);
    f = fopen(path, "rbe");
    if (f == NULL)
        return -1;
    data = malloc(1 << 18);
    if (data != NULL) {
        size = fread(data, 1, 1 << 18, f);
        r = parse_tzif(data, size);
        if (r != 0)
            release();
        free(data);
    }
    fclose(f);
    return r;
}

static void use_utc(void)
{
    zone.rule.std_name = "UTC";
    zone.has_rule = 1;
}

/* Reloads the zone when TZ has changed. The lock is held. */
static void update(void)
{
    const char *tz = getenv("TZ");
    char key[PATH_MAX];
    int saved = errno;

    snprintf(key, sizeof key, "%s", tz == NULL ? "\1" : tz);
    if (loaded && strcmp(key, loaded_tz) == 0)
        return;
    strcpy(loaded_tz, key);
    loaded = 1;
    release();
    if (tz == NULL) {
        if (load_file("/etc/localtime") != 0)
            use_utc();
    } else if (*tz == '\0') {
        use_utc();
    } else if (*tz == ':') {
        if (load_file(tz + 1) != 0)
            use_utc();
    } else if (load_file(tz) != 0) {
        if (parse_rule(tz, &zone.rule) == 0)
            zone.has_rule = 1;
        else
            use_utc();
    }
    /* the globals describe the most recent rule */
    if (zone.has_rule) {
        px_tzname[0] = (char *)zone.rule.std_name;
        px_tzname[1] = (char *)(zone.rule.has_dst ? zone.rule.dst_name : zone.rule.std_name);
        px_timezone = -zone.rule.std;
        px_daylight = zone.rule.has_dst;
    } else {
        px_daylight = 0;
        for (int i = 0; i < zone.types; i++) {
            if (zone.type[i].isdst) {
                px_tzname[1] = (char *)zone.type[i].name;
                px_daylight = 1;
            } else {
                px_tzname[0] = (char *)zone.type[i].name;
                px_timezone = -zone.type[i].gmtoff;
            }
        }
    }
    errno = saved;
}

void px_tzset(void)
{
    pthread_mutex_lock(&lock);
    update();
    pthread_mutex_unlock(&lock);
}

struct px_offset px_tz_at(long long t)
{
    struct px_offset r;

    pthread_mutex_lock(&lock);
    update();
    if (zone.count > 0 && t < zone.at[zone.count - 1]) {
        int lo = 0, hi = zone.count;            /* first transition after t */

        while (lo < hi) {
            int mid = (lo + hi) / 2;

            if (zone.at[mid] <= t)
                lo = mid + 1;
            else
                hi = mid;
        }
        r = zone.type[lo == 0 ? 0 : zone.index[lo - 1]];
    } else if (zone.has_rule) {
        r = rule_at(&zone.rule, t);
    } else {
        r = zone.type[zone.count > 0 ? zone.index[zone.count - 1] : 0];
    }
    pthread_mutex_unlock(&lock);
    return r;
}
