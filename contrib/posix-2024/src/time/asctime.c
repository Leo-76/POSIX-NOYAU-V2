/* asctime - POSIX.1-2024, <time.h> */
#include "px_time.h"
#include <stdio.h>

/* Removed from recent issues for asctime_r, but still declared by ISO C. */
char *px_asctime(const struct tm *tm)
{
    static const char day[7][4] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char month[12][4] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    static char out[80];

    snprintf(out, sizeof out, "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n",
             tm->tm_wday >= 0 && tm->tm_wday < 7 ? day[tm->tm_wday] : "???",
             tm->tm_mon >= 0 && tm->tm_mon < 12 ? month[tm->tm_mon] : "???",
             tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec, 1900 + tm->tm_year);
    return out;
}
