/* strftime - POSIX.1-2024, <time.h> */
#include "px_time.h"
#include <stdio.h>
#include <string.h>

static const char *const days[7] = {"Sunday", "Monday", "Tuesday", "Wednesday",
                                    "Thursday", "Friday", "Saturday"};
static const char *const months[12] = {"January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"};

struct out {
    char *s;
    size_t len, max;
};

static void put(struct out *o, const char *s, size_t n)
{
    for (size_t i = 0; i < n; i++, o->len++)
        if (o->len < o->max)
            o->s[o->len] = s[i];
}

static void number(struct out *o, long long v, int width, char pad)
{
    char buf[32];
    int n = snprintf(buf, sizeof buf, pad == '0' ? "%0*lld" : "%*lld", width, v);

    put(o, buf, (size_t)n);
}

static int leap(long long y)
{
    return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0);
}

/* ISO 8601 week number; *year receives the week-based year. */
static int iso_week(const struct tm *tm, long long *year)
{
    long long y = 1900LL + tm->tm_year;
    int monday = (tm->tm_wday + 6) % 7;
    int thursday = tm->tm_yday - monday + 3;

    if (thursday < 0) {
        y--;
        thursday += 365 + leap(y);
    } else if (thursday >= 365 + leap(y)) {
        thursday -= 365 + leap(y);
        y++;
    }
    *year = y;
    return thursday / 7 + 1;
}

static void format(struct out *o, const char *f, const struct tm *tm)
{
    long long year = 1900LL + tm->tm_year, iso;
    const char *day = tm->tm_wday >= 0 && tm->tm_wday < 7 ? days[tm->tm_wday] : "?";
    const char *month = tm->tm_mon >= 0 && tm->tm_mon < 12 ? months[tm->tm_mon] : "?";
    int h12 = tm->tm_hour % 12 ? tm->tm_hour % 12 : 12;

    for (; *f != '\0'; f++) {
        if (*f != '%') {
            put(o, f, 1);
            continue;
        }
        f++;
        if (*f == 'E' || *f == 'O')      /* no alternative forms in the C locale */
            f++;
        switch (*f) {
        case 'a': put(o, day, strnlen(day, 3)); break;
        case 'A': put(o, day, strlen(day)); break;
        case 'b': case 'h': put(o, month, strnlen(month, 3)); break;
        case 'B': put(o, month, strlen(month)); break;
        case 'c': format(o, "%a %b %e %H:%M:%S %Y", tm); break;
        case 'C': number(o, year / 100, 2, '0'); break;
        case 'd': number(o, tm->tm_mday, 2, '0'); break;
        case 'D': case 'x': format(o, "%m/%d/%y", tm); break;
        case 'e': number(o, tm->tm_mday, 2, ' '); break;
        case 'F': format(o, "%Y-%m-%d", tm); break;
        case 'g': iso_week(tm, &iso); number(o, (iso % 100 + 100) % 100, 2, '0'); break;
        case 'G': iso_week(tm, &iso); number(o, iso, 1, '0'); break;
        case 'H': number(o, tm->tm_hour, 2, '0'); break;
        case 'I': number(o, h12, 2, '0'); break;
        case 'j': number(o, tm->tm_yday + 1, 3, '0'); break;
        case 'm': number(o, tm->tm_mon + 1, 2, '0'); break;
        case 'M': number(o, tm->tm_min, 2, '0'); break;
        case 'n': put(o, "\n", 1); break;
        case 'p': put(o, tm->tm_hour < 12 ? "AM" : "PM", 2); break;
        case 'r': format(o, "%I:%M:%S %p", tm); break;
        case 'R': format(o, "%H:%M", tm); break;
        case 'S': number(o, tm->tm_sec, 2, '0'); break;
        case 's': {
            struct tm copy = *tm;

            number(o, (long long)mktime(&copy), 1, '0');
            break;
        }
        case 't': put(o, "\t", 1); break;
        case 'T': case 'X': format(o, "%H:%M:%S", tm); break;
        case 'u': number(o, tm->tm_wday ? tm->tm_wday : 7, 1, '0'); break;
        case 'U': number(o, (tm->tm_yday + 7 - tm->tm_wday) / 7, 2, '0'); break;
        case 'V': number(o, iso_week(tm, &iso), 2, '0'); break;
        case 'w': number(o, tm->tm_wday, 1, '0'); break;
        case 'W': number(o, (tm->tm_yday + 7 - (tm->tm_wday + 6) % 7) / 7, 2, '0'); break;
        case 'y': number(o, (year % 100 + 100) % 100, 2, '0'); break;
        case 'Y': number(o, year, 1, '0'); break;
        case 'z': {
            long off = tm->tm_gmtoff, a = off < 0 ? -off : off;

            put(o, off < 0 ? "-" : "+", 1);
            number(o, a / 3600 * 100 + a / 60 % 60, 4, '0');
            break;
        }
        case 'Z': if (tm->tm_zone != NULL) put(o, tm->tm_zone, strlen(tm->tm_zone)); break;
        case '%': put(o, "%", 1); break;
        case '\0': return;
        default: put(o, "%", 1); put(o, f, 1); break;
        }
    }
}

/* Field widths and the '+' flag of Issue 8 are not supported. */
size_t px_strftime(char *restrict s, size_t max, const char *restrict fmt,
                   const struct tm *restrict tm)
{
    struct out o = {s, 0, max};

    format(&o, fmt, tm);
    if (o.len >= max)
        return 0;
    s[o.len] = '\0';
    return o.len;
}
