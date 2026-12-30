/* <time.h>, compared with libc in UTC and the C locale. */
#include "px_time.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 20) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

static int same_tm(const struct tm *a, const struct tm *b)
{
    return a->tm_year == b->tm_year && a->tm_mon == b->tm_mon && a->tm_mday == b->tm_mday
        && a->tm_hour == b->tm_hour && a->tm_min == b->tm_min && a->tm_sec == b->tm_sec
        && a->tm_wday == b->tm_wday && a->tm_yday == b->tm_yday;
}

int main(void)
{
    static const char formats[] = "aAbBcCdDeFgGhHIjmMnprRStTuUVwWxXyYzZ%";
    static const char *const round_trip[] = {
        "%Y-%m-%d %H:%M:%S", "%c", "%d %B %Y %I:%M:%S %p", "%D %T", "%A, %b %e %Y %R",
    };

    setenv("TZ", "UTC0", 1);
    tzset();
    srand(24);
    for (int it = 0; it < 20000; it++) {
        /* years 1000 to 9999 */
        time_t t = -30610224000LL + (((long long)rand() << 20) ^ rand()) % 284000000000LL;
        struct tm a, b;

        CHECK(px_gmtime_r(&t, &a) && gmtime_r(&t, &b) && same_tm(&a, &b));
        CHECK(px_timegm(&a) == t);
        CHECK(strcmp(px_asctime(&a), asctime(&b)) == 0);
        for (const char *f = formats; *f; f++) {
            char fmt[3] = {'%', *f, 0}, mine[128], theirs[128];
            size_t n = px_strftime(mine, sizeof mine, fmt, &a);
            size_t m = strftime(theirs, sizeof theirs, fmt, &b);

            checks++;
            if (n != m || memcmp(mine, theirs, n) != 0)
                if (failures++ < 20)
                    printf("FAIL %s year %d: '%.*s' / '%.*s'\n", fmt, a.tm_year + 1900,
                           (int)n, mine, (int)m, theirs);
        }
        for (size_t i = 0; i < sizeof round_trip / sizeof *round_trip; i++) {
            char s[128];
            struct tm r = {0};

            if (a.tm_year < 69 || a.tm_year > 168)      /* range of two-digit years */
                continue;
            strftime(s, sizeof s, round_trip[i], &b);
            char *end = px_strptime(s, round_trip[i], &r);
            CHECK(end && *end == '\0' && r.tm_year == a.tm_year && r.tm_mon == a.tm_mon
                  && r.tm_mday == a.tm_mday && r.tm_hour == a.tm_hour && r.tm_min == a.tm_min);
        }

        struct tm u = {.tm_year = rand() % 300, .tm_mon = rand() % 100 - 50,
                       .tm_mday = rand() % 1000 - 500, .tm_hour = rand() % 200 - 100,
                       .tm_min = rand() % 500 - 250, .tm_sec = rand() % 500 - 250};
        struct tm v = u;
        CHECK(px_timegm(&u) == timegm(&v) && same_tm(&u, &v));
    }
    char small[4];
    struct tm x = {0};
    CHECK(px_strftime(small, sizeof small, "%Y", &x) == 0);
    CHECK(px_strptime("13", "%m", &x) == NULL);
    CHECK(labs((long)(px_time(NULL) - time(NULL))) <= 1);
    struct timespec ts, req = {0, 1000000};
    CHECK(px_clock_gettime(CLOCK_MONOTONIC, &ts) == 0 && px_clock_getres(CLOCK_MONOTONIC, &ts) == 0);
    CHECK(px_nanosleep(&req, NULL) == 0 && px_clock_nanosleep(CLOCK_MONOTONIC, 0, &req, NULL) == 0);
    CHECK(px_timespec_get(&ts, TIME_UTC) == TIME_UTC && px_clock() >= 0);
    CHECK(px_difftime(10, 4) == 6.0);
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
