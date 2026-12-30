/* getdate - POSIX.1-2024, <time.h> */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "px_time.h"
#include "civil.h"

int px_getdate_err;

static struct tm *fail(int error)
{
    px_getdate_err = error;
    return NULL;
}

/* Completes the fields that the template did not set, as POSIX describes. */
static int complete(struct tm *tm, const struct tm *now)
{
    int has_wday = tm->tm_wday >= 0, has_year = tm->tm_year != -10000, has_mon = tm->tm_mon >= 0;
    int has_mday = tm->tm_mday >= 0, has_hour = tm->tm_hour >= 0;
    int has_min = tm->tm_min >= 0, has_sec = tm->tm_sec >= 0;

    if (!has_hour && !has_min && !has_sec) {
        tm->tm_hour = now->tm_hour;
        tm->tm_min = now->tm_min;
        tm->tm_sec = now->tm_sec;
    } else {
        if (!has_hour)
            tm->tm_hour = 0;
        if (!has_min)
            tm->tm_min = 0;
        if (!has_sec)
            tm->tm_sec = 0;
    }
    if (!has_year && !has_mon && !has_mday) {
        tm->tm_year = now->tm_year;
        tm->tm_mon = now->tm_mon;
        tm->tm_mday = now->tm_mday;
        if (has_wday)                   /* today or the next such weekday */
            tm->tm_mday += (tm->tm_wday - now->tm_wday + 7) % 7;
        else if (has_hour && (tm->tm_hour < now->tm_hour
                 || (tm->tm_hour == now->tm_hour && tm->tm_min < now->tm_min)))
            tm->tm_mday++;              /* that time has passed: tomorrow */
    } else {
        if (has_mon && !has_year)
            tm->tm_year = now->tm_year + (tm->tm_mon < now->tm_mon);
        else if (!has_year)
            tm->tm_year = now->tm_year;
        if (!has_mon)
            tm->tm_mon = has_year ? 0 : now->tm_mon;
        if (!has_mday) {
            tm->tm_mday = 1;
            if (has_wday) {             /* first such weekday of the month */
                long long first = px_days_from_civil(1900LL + tm->tm_year, tm->tm_mon + 1, 1);

                tm->tm_mday += (tm->tm_wday - (int)(((first + 4) % 7 + 7) % 7) + 7) % 7;
            }
        }
    }
    if (has_mday) {                     /* reject dates such as February 31 */
        struct tm check = {.tm_year = tm->tm_year, .tm_mon = tm->tm_mon, .tm_mday = tm->tm_mday, .tm_hour = 12};

        if (px_mktime(&check) == (time_t)-1 || check.tm_mday != tm->tm_mday)
            return -1;
    }
    return 0;
}

struct tm *px_getdate(const char *string)
{
    static struct tm result;
    const char *path = getenv("DATEMSK");
    char line[512];
    struct stat st;
    struct tm now;
    time_t t = px_time(NULL);
    FILE *f;

    if (path == NULL || *path == '\0')
        return fail(1);
    f = fopen(path, "re");
    if (f == NULL)
        return fail(2);
    if (fstat(fileno(f), &st) != 0) {
        fclose(f);
        return fail(3);
    }
    if (!S_ISREG(st.st_mode)) {
        fclose(f);
        return fail(4);
    }
    px_tzset();
    px_localtime_r(&t, &now);
    while (fgets(line, sizeof line, f) != NULL) {
        struct tm tm = {.tm_sec = -1, .tm_min = -1, .tm_hour = -1, .tm_mday = -1, .tm_mon = -1,
                        .tm_year = -10000, .tm_wday = -1, .tm_yday = -1, .tm_isdst = -1};
        char *end;

        line[strcspn(line, "\n")] = '\0';
        if (*line == '\0')
            continue;
        end = px_strptime(string, line, &tm);
        if (end == NULL || *end != '\0')
            continue;
        fclose(f);
        if (complete(&tm, &now) != 0)
            return fail(8);
        tm.tm_isdst = -1;
        if (px_mktime(&tm) == (time_t)-1)
            return fail(8);
        result = tm;
        return &result;
    }
    if (ferror(f)) {
        fclose(f);
        return fail(5);
    }
    fclose(f);
    return fail(7);
}
