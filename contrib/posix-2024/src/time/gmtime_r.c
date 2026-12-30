/* gmtime_r - POSIX.1-2024, <time.h> */
#include "px_time.h"
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include "civil.h"

struct tm *px_gmtime_r(const time_t *restrict timer, struct tm *restrict out)
{
    long long t = *timer, days = t / 86400, secs = t % 86400;
    long long z, era, doe, yoe, y, doy, mp;

    if (secs < 0) {
        secs += 86400;
        days--;
    }
    /* civil date from a day count, with years starting in March */
    z = days + 719468;
    era = (z >= 0 ? z : z - 146096) / 146097;
    doe = z - era * 146097;
    yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = yoe + era * 400;
    doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    mp = (5 * doy + 2) / 153;
    y += mp >= 10;
    if (y - 1900 > INT_MAX || y - 1900 < INT_MIN) {
        errno = EOVERFLOW;
        return NULL;
    }
    out->tm_year = (int)(y - 1900);
    out->tm_mon = (int)(mp < 10 ? mp + 2 : mp - 10);
    out->tm_mday = (int)(doy - (153 * mp + 2) / 5 + 1);
    out->tm_hour = (int)(secs / 3600);
    out->tm_min = (int)(secs / 60 % 60);
    out->tm_sec = (int)(secs % 60);
    out->tm_wday = (int)((days % 7 + 11) % 7);
    out->tm_yday = (int)(days - px_days_from_civil(y, 1, 1));
    out->tm_isdst = 0;
    out->tm_gmtoff = 0;
    out->tm_zone = "GMT";
    return out;
}
