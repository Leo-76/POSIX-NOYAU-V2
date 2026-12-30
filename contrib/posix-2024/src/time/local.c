/* Conversions between time_t and local broken-down time. */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "px_time.h"
#include "civil.h"
#include "tz.h"

struct tm *px_localtime_r(const time_t *restrict timer, struct tm *restrict out)
{
    struct px_offset o;
    time_t shifted;

    if (*timer > 67767976233316800LL || *timer < -67768100567971200LL) {
        errno = EOVERFLOW;
        return NULL;
    }
    o = px_tz_at(*timer);
    shifted = *timer + o.gmtoff;
    if (px_gmtime_r(&shifted, out) == NULL)
        return NULL;
    out->tm_isdst = o.isdst;
    out->tm_gmtoff = o.gmtoff;
    out->tm_zone = o.name;
    return out;
}

struct tm *px_localtime(const time_t *timer)
{
    static struct tm out;

    px_tzset();
    return px_localtime_r(timer, &out);
}

/* Normalises the fields. tm_isdst selects between ambiguous local times. */
time_t px_mktime(struct tm *tm)
{
    long long year = 1900LL + tm->tm_year, month = tm->tm_mon, local, t = 0;
    long probe[3], chosen = 0;
    int found = 0, want = tm->tm_isdst < 0 ? -1 : tm->tm_isdst > 0, matched = 0;

    px_tzset();
    year += month / 12 - (month % 12 < 0);
    month = (month % 12 + 12) % 12;
    local = (px_days_from_civil(year, (int)month + 1, 1) + tm->tm_mday - 1LL) * 86400
          + tm->tm_hour * 3600LL + tm->tm_min * 60LL + tm->tm_sec;
    probe[0] = px_tz_at(local - 86400).gmtoff;
    probe[1] = px_tz_at(local + 86400).gmtoff;
    probe[2] = px_tz_at(local - probe[0]).gmtoff;
    for (int i = 0; i < 3; i++) {       /* offsets that give back this local time */
        struct px_offset o = px_tz_at(local - probe[i]);
        int match = want < 0 || o.isdst == want;

        if (o.gmtoff == probe[i] && (!found || (match && !matched))) {
            found = 1;
            matched = match;
            chosen = probe[i];
        }
    }
    if (!found) {
        chosen = probe[0];              /* skipped time: use the offset before the gap */
    } else if (!matched) {
        /* tm_isdst contradicts the zone: apply the offset of the requested kind */
        for (int month_off = 1; month_off <= 12 && !matched; month_off++)
            for (int sign = -1; sign <= 1 && !matched; sign += 2) {
                struct px_offset o = px_tz_at(local - chosen + sign * month_off * 2630000LL);

                if (o.isdst == want) {
                    chosen = o.gmtoff;
                    matched = 1;
                }
            }
    }
    t = local - chosen;
    time_t result = (time_t)t;
    struct tm normalised;

    if (px_localtime_r(&result, &normalised) == NULL || normalised.tm_year != (int)normalised.tm_year) {
        errno = EOVERFLOW;
        return -1;
    }
    *tm = normalised;
    return result;
}

char *px_asctime_r(const struct tm *restrict tm, char *restrict buf)
{
    static const char day[7][4] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char month[12][4] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    char out[80];
    int n = snprintf(out, sizeof out, "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n",
                     tm->tm_wday >= 0 && tm->tm_wday < 7 ? day[tm->tm_wday] : "???",
                     tm->tm_mon >= 0 && tm->tm_mon < 12 ? month[tm->tm_mon] : "???",
                     tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec, 1900 + tm->tm_year);

    if (n >= 26) {                      /* the caller's buffer holds 26 bytes */
        errno = EOVERFLOW;
        return NULL;
    }
    return memcpy(buf, out, (size_t)n + 1);
}

char *px_ctime(const time_t *timer)
{
    struct tm *tm = px_localtime(timer);

    return tm == NULL ? NULL : px_asctime(tm);
}

char *px_ctime_r(const time_t *timer, char *buf)
{
    struct tm tm;

    return px_localtime_r(timer, &tm) == NULL ? NULL : px_asctime_r(&tm, buf);
}
