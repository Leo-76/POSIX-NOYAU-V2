#include "common.h"
static int digits(const char **s, int n) {
    int v = 0;
    while (n--) { if (!isdigit((unsigned char)**s)) die(2, "invalid date"); v = v * 10 + *(*s)++ - '0'; }
    return v;
}
static struct timespec stamp(const char *s, int iso) {     /* -t [[CC]YY]MMDDhhmm[.SS]  or  -d ISO 8601 */
    struct tm t = {0};
    long nsec = 0; int utc = 0;
    if (iso) {
        t.tm_year = digits(&s, 4) - 1900; if (*s++ != '-') die(2, "invalid date");
        t.tm_mon = digits(&s, 2) - 1; if (*s++ != '-') die(2, "invalid date");
        t.tm_mday = digits(&s, 2); if (*s != 'T' && *s != ' ') die(2, "invalid date");
        s++; t.tm_hour = digits(&s, 2); if (*s++ != ':') die(2, "invalid date");
        t.tm_min = digits(&s, 2); if (*s++ != ':') die(2, "invalid date");
        t.tm_sec = digits(&s, 2);
        if (*s == '.' || *s == ',') for (long scale = 100000000; isdigit((unsigned char)*++s); scale /= 10) nsec += (*s - '0') * scale;
        if (*s == 'Z') utc = 1, s++;
    } else {
        size_t len = strcspn(s, ".");
        time_t now = time(NULL);
        t.tm_year = localtime(&now)->tm_year;
        if (len == 12) t.tm_year = digits(&s, 4) - 1900;
        else if (len == 10) { int y = digits(&s, 2); t.tm_year = y < 69 ? y + 100 : y; }
        else if (len != 8) die(2, "invalid date");
        t.tm_mon = digits(&s, 2) - 1; t.tm_mday = digits(&s, 2); t.tm_hour = digits(&s, 2); t.tm_min = digits(&s, 2);
        if (*s == '.') s++, t.tm_sec = digits(&s, 2);
    }
    if (*s || t.tm_mon > 11 || t.tm_mday > 31 || t.tm_hour > 23 || t.tm_min > 59 || t.tm_sec > 60) die(2, "invalid date");
    if (utc) setenv("TZ", "UTC0", 1), tzset();
    t.tm_isdst = -1;
    return (struct timespec){mktime(&t), nsec};
}
int main(int argc, char **argv) {
    prog = "touch";
    int a = 0, m = 0, create = 1, c;
    struct timespec when[2] = {{0, UTIME_NOW}, {0, UTIME_NOW}};
    while ((c = getopt(argc, argv, "acmr:t:d:")) != -1) {
        if (c == 'a') a = 1; else if (c == 'm') m = 1; else if (c == 'c') create = 0;
        else if (c == 'r') { struct stat s; if (stat(optarg, &s)) die(1, "%s: %s", optarg, strerror(errno)); when[0] = s.st_atim; when[1] = s.st_mtim; }
        else if (c == 't' || c == 'd') when[0] = when[1] = stamp(optarg, c == 'd');
        else return 2;
    }
    NEXT(argv, argc);
    if (!argc) die(2, "missing operand");
    if (a && !m) when[1].tv_nsec = UTIME_OMIT;
    if (m && !a) when[0].tv_nsec = UTIME_OMIT;
    for (int i = 0; i < argc; i++) {
        if (create) {
            int fd = open(argv[i], O_WRONLY | O_CREAT | O_NOCTTY | O_NONBLOCK, 0666);
            if (fd >= 0) close(fd);
        }
        if (utimensat(AT_FDCWD, argv[i], when, 0) && !(!create && errno == ENOENT)) warn(argv[i]);
    }
    return status;
}
