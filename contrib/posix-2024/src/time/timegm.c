/* timegm - POSIX.1-2024, <time.h> */
#include "px_time.h"
#include "civil.h"

/* Out-of-range fields are normalised and written back. */
time_t px_timegm(struct tm *tm)
{
    long long year = 1900LL + tm->tm_year + tm->tm_mon / 12;
    int month = tm->tm_mon % 12;
    time_t t;

    if (month < 0) {
        month += 12;
        year--;
    }
    t = (px_days_from_civil(year, month + 1, 1) + tm->tm_mday - 1) * 86400LL
        + tm->tm_hour * 3600LL + tm->tm_min * 60LL + tm->tm_sec;
    return px_gmtime_r(&t, tm) ? t : (time_t)-1;
}
