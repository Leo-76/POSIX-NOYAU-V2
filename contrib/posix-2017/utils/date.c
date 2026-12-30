#include "common.h"
#include <sys/time.h>
int main(int argc, char **argv) {
    prog = "date";
    setlocale(LC_TIME, "");
    int c;
    while ((c = getopt(argc, argv, "u")) != -1) { if (c != 'u') return 1; setenv("TZ", "UTC0", 1); }
    NEXT(argv, argc);
    time_t now = time(NULL);
    const char *fmt = "%a %b %e %H:%M:%S %Z %Y";
    if (argc && argv[0][0] == '+') fmt = argv[0] + 1;
    else if (argc) {                           /* XSI: mmddhhmm[[cc]yy] sets the clock */
        const char *s = argv[0]; size_t n = strlen(s);
        if ((n != 8 && n != 10 && n != 12) || strspn(s, "0123456789") != n) die(1, "invalid date");
        struct tm t = *localtime(&now);
        int f[6]; for (size_t i = 0; i < n / 2; i++) f[i] = (s[2 * i] - '0') * 10 + s[2 * i + 1] - '0';
        t.tm_mon = f[0] - 1; t.tm_mday = f[1]; t.tm_hour = f[2]; t.tm_min = f[3]; t.tm_sec = 0; t.tm_isdst = -1;
        if (n == 10) t.tm_year = f[4] < 69 ? f[4] + 100 : f[4];
        if (n == 12) t.tm_year = f[4] * 100 + f[5] - 1900;
        struct timespec ts = {mktime(&t), 0};
        if (clock_settime(CLOCK_REALTIME, &ts)) die(1, "cannot set date: %s", strerror(errno));
        now = ts.tv_sec;
    }
    char buf[4096];
    if (*fmt) { if (!strftime(buf, sizeof buf, fmt, localtime(&now))) *buf = 0; } else *buf = 0;
    puts(buf);
    return finish();
}
