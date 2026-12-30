/* Time zones, mktime, timers and wide character streams, against the libc. */
#include "px_stdio.h"
#include "px_time.h"
#include "px_wchar.h"
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>

static long checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond) && failures++ < 30) \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
} while (0)

static int same_tm(const struct tm *a, const struct tm *b)
{
    return a->tm_year == b->tm_year && a->tm_mon == b->tm_mon && a->tm_mday == b->tm_mday
        && a->tm_hour == b->tm_hour && a->tm_min == b->tm_min && a->tm_sec == b->tm_sec
        && a->tm_wday == b->tm_wday && a->tm_yday == b->tm_yday && a->tm_isdst == b->tm_isdst
        && a->tm_gmtoff == b->tm_gmtoff;
}

static void test_zones(void)
{
    static const char *const zones[] = {"UTC0", "Europe/Paris", "America/New_York", "Australia/Lord_Howe",
        "Asia/Kolkata", "America/Santiago", "Africa/Casablanca", "Pacific/Apia", "EST5EDT,M3.2.0,M11.1.0",
        "NZST-12NZDT,M9.5.0,M4.1.0/3", "<+0330>-3:30", "XXX3YYY,J60/1,J300/1", ":Europe/London", ""};

    for (size_t z = 0; z < sizeof zones / sizeof *zones; z++) {
        setenv("TZ", zones[z], 1);
        tzset();
        px_tzset();
        CHECK(px_timezone == timezone || strchr(zones[z], '/') != NULL);
        for (int i = 0; i < 20000; i++) {
            long long r = ((long long)rand() << 20 ^ rand()) % 6000000000LL - 2500000000LL;
            time_t t = i % 2 ? (time_t)r : (time_t)(1700000000 + i * 1799L);
            struct tm a, b;

            /* glibc repeats the 1970 transitions for earlier years of a TZ rule */
            if (t < 86400 && strchr(zones[z], ',') != NULL)
                continue;
            px_localtime_r(&t, &a);
            localtime_r(&t, &b);
            checks++;
            /* the abbreviation of an empty TZ is implementation-defined */
            if (!same_tm(&a, &b) || (*zones[z] != '\0' && strcmp(a.tm_zone, b.tm_zone) != 0)) {
                if (failures++ < 30)
                    printf("FAIL localtime %s %lld: %d-%d %d:%d %ld %s / %d-%d %d:%d %ld %s\n", zones[z],
                           (long long)t, a.tm_mon + 1, a.tm_mday, a.tm_hour, a.tm_min, a.tm_gmtoff, a.tm_zone,
                           b.tm_mon + 1, b.tm_mday, b.tm_hour, b.tm_min, b.tm_gmtoff, b.tm_zone);
                continue;
            }
            /* mktime inverts it */
            struct tm c = a;
            time_t back = px_mktime(&c);
            CHECK(back != -1 && same_tm(&c, &a));
        }
        /* out of range fields are normalised */
        for (int i = 0; i < 2000; i++) {
            struct tm a = {.tm_year = 75 + rand() % 75, .tm_mon = rand() % 40 - 20, .tm_mday = rand() % 100 - 50,
                           .tm_hour = 12, .tm_min = rand() % 200 - 100, .tm_sec = rand() % 200 - 100, .tm_isdst = -1};
            struct tm b = a;
            time_t x = px_mktime(&a), y = mktime(&b);

            checks++;
            if ((x != y || !same_tm(&a, &b)) && failures++ < 30)
                printf("FAIL mktime %s: %lld / %lld (%d-%d-%d)\n", zones[z], (long long)x, (long long)y,
                       b.tm_year + 1900, b.tm_mon + 1, b.tm_mday);
        }
    }
    setenv("TZ", "Europe/Paris", 1);
    px_tzset();
    CHECK(strcmp(px_tzname[0], "CET") == 0 && strcmp(px_tzname[1], "CEST") == 0 && px_daylight && px_timezone == -3600);
    struct tm gap = {.tm_year = 126, .tm_mon = 2, .tm_mday = 29, .tm_hour = 2, .tm_min = 30, .tm_isdst = -1};
    CHECK(px_mktime(&gap) != -1 && gap.tm_hour == 3 && gap.tm_isdst == 1);
    time_t t = 0;
    char buf[64];
    CHECK(strcmp(px_ctime(&t), "Thu Jan  1 01:00:00 1970\n") == 0);
    CHECK(px_ctime_r(&t, buf) != NULL && strcmp(buf, "Thu Jan  1 01:00:00 1970\n") == 0);

    char path[] = "/tmp/px-datemsk-XXXXXX";
    int fd = mkstemp(path);
    CHECK(fd >= 0 && write(fd, "%d/%m/%Y %H:%M\n%A\n", 18) == 18);
    close(fd);
    setenv("DATEMSK", path, 1);
    struct tm *d = px_getdate("24/12/2026 18:45");
    CHECK(d != NULL && d->tm_mday == 24 && d->tm_mon == 11 && d->tm_year == 126 && d->tm_hour == 18 && d->tm_wday == 4);
    d = px_getdate("Friday");
    CHECK(d != NULL && d->tm_wday == 5);
    CHECK(px_getdate("31/02/2026 10:00") == NULL && px_getdate_err == 8);
    CHECK(px_getdate("n'importe quoi") == NULL && px_getdate_err == 7);
    unsetenv("DATEMSK");
    CHECK(px_getdate("24/12/2026 18:45") == NULL && px_getdate_err == 1);
    unlink(path);
    unsetenv("TZ");
}

static volatile sig_atomic_t ticks;
static void on_tick(int s) { (void)s; ticks++; }

static void test_timers(void)
{
    clockid_t id, theirs;
    struct timespec ts;
    px_timer_t timer;
    struct sigevent ev = {.sigev_notify = SIGEV_SIGNAL, .sigev_signo = SIGUSR1};
    struct itimerspec spec = {{0, 5000000}, {0, 5000000}}, got;

    CHECK(px_clock_getcpuclockid(0, &id) == 0 && clock_gettime(id, &ts) == 0);
    CHECK(px_clock_getcpuclockid(getpid(), &id) == 0 && clock_getcpuclockid(getpid(), &theirs) == 0 && id == theirs);
    CHECK(px_clock_getcpuclockid(2000000000, &id) == ESRCH);
    signal(SIGUSR1, on_tick);
    CHECK(px_timer_create(CLOCK_MONOTONIC, &ev, &timer) == 0);
    CHECK(px_timer_settime(timer, 0, &spec, NULL) == 0);
    while (ticks < 3)
        pause();
    CHECK(px_timer_gettime(timer, &got) == 0 && got.it_interval.tv_nsec == 5000000);
    CHECK(px_timer_getoverrun(timer) >= 0);
    CHECK(px_timer_delete(timer) == 0 && px_timer_delete(timer) == -1 && errno == EINVAL);
    ev.sigev_notify = SIGEV_THREAD;
    CHECK(px_timer_create(CLOCK_MONOTONIC, &ev, &timer) == -1 && errno == ENOTSUP);
}

static void test_wide(void)
{
    wchar_t w[64], v[64], *mem;
    size_t size;
    int n = 0;

    CHECK(px_swprintf(w, 64, L"%d|%5s|%-4ls|%lc", 42, "ab", L"cd", (wint_t)L'e') == 15);
    CHECK(wcscmp(w, L"42|   ab|cd  |e") == 0);
    (void)v;
    CHECK(px_swprintf(w, 4, L"%s", "abcdef") < 0 && wcscmp(w, L"abc") == 0);
    CHECK(px_swprintf(w, 7, L"%s", "abcdef") == 6);
    CHECK(px_swscanf(L"17 mot X", L"%d %ls %n", &n, v, &(int){0}) == 2 && n == 17 && wcscmp(v, L"mot") == 0);

    px_FILE *f = px_tmpfile();
    CHECK(f != NULL && px_fwide(f, 0) == 0);
    CHECK(px_fputwc(L'a', f) == L'a' && px_fwide(f, -1) > 0);
    CHECK(px_fputws(L"bc\n", f) == 0 && px_fwprintf(f, L"%d\n", 7) == 2);
    CHECK(px_fputwc((wchar_t)0x20ac, f) == WEOF && errno == EILSEQ);
    px_clearerr(f);
    px_rewind(f);
    CHECK(px_fgetwc(f) == L'a' && px_ungetwc(L'z', f) == L'z' && px_getwc(f) == L'z');
    CHECK(px_fgetws(w, 64, f) == w && wcscmp(w, L"bc\n") == 0);
    CHECK(px_fwscanf(f, L"%d", &n) == 1 && n == 7);
    CHECK(px_fgetwc(f) == L'\n' && px_fgetwc(f) == WEOF && px_fgetws(w, 64, f) == NULL);
    px_fclose(f);
    f = px_tmpfile();
    px_fputs("x", f);
    CHECK(px_fwide(f, 1) < 0);
    px_fclose(f);

    f = px_open_wmemstream(&mem, &size);
    CHECK(f != NULL);
    for (int i = 0; i < 100; i++)
        px_fputwc(L'a' + i % 26, f);
    px_fflush(f);
    CHECK(size == 100 && mem[99] == L'a' + 99 % 26 && mem[100] == L'\0');
    px_fclose(f);
    free(mem);

    for (wchar_t c = 0; c < 300; c++)
        CHECK(px_wcwidth(c) == wcwidth(c));
    CHECK(px_wcswidth(L"abc", 2) == 2 && px_wcswidth(L"a\tb", 3) == -1);
    struct tm tm = {.tm_year = 126, .tm_mon = 11, .tm_mday = 28, .tm_wday = 1};
    CHECK(px_wcsftime(w, 64, L"%Y-%m-%d %A", &tm) == 17 && wcscmp(w, L"2026-12-28 Monday") == 0);
    CHECK(px_wcsftime(w, 3, L"%Y", &tm) == 0);
}

int main(void)
{
    srand(7);
    test_zones();
    test_timers();
    test_wide();
    printf("%ld checks, %ld failures\n", checks, failures);
    return failures != 0;
}
