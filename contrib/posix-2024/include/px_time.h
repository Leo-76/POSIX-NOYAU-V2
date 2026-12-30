/* <time.h>; every function is prefixed with px_. */
#ifndef PX_TIME_H
#define PX_TIME_H

#include <time.h>
#include <locale.h>
#include <stddef.h>
#include <signal.h>

typedef int px_timer_t;

/* Set by px_tzset; px_getdate_err by px_getdate. */
extern char *px_tzname[2];
extern long px_timezone;
extern int px_daylight;
extern int px_getdate_err;

char *px_asctime(const struct tm *tm);
clock_t px_clock(void);
int px_clock_getres(clockid_t id, struct timespec *ts);
int px_clock_gettime(clockid_t id, struct timespec *ts);
int px_clock_nanosleep(clockid_t id, int flags, const struct timespec *req, struct timespec *rem);
int px_clock_settime(clockid_t id, const struct timespec *ts);
double px_difftime(time_t end, time_t start);
struct tm *px_gmtime(const time_t *timer);
struct tm *px_gmtime_r(const time_t *restrict timer, struct tm *restrict out);
int px_nanosleep(const struct timespec *req, struct timespec *rem);
size_t px_strftime(char *restrict s, size_t max, const char *restrict fmt, const struct tm *restrict tm);
size_t px_strftime_l(char *restrict s, size_t max, const char *restrict fmt, const struct tm *restrict tm, locale_t loc);
char *px_strptime(const char *restrict s, const char *restrict fmt, struct tm *restrict tm);
time_t px_time(time_t *out);
time_t px_timegm(struct tm *tm);
int px_timespec_get(struct timespec *ts, int base);

void px_tzset(void);
struct tm *px_localtime_r(const time_t *restrict timer, struct tm *restrict out);
struct tm *px_localtime(const time_t *timer);
time_t px_mktime(struct tm *tm);
char *px_asctime_r(const struct tm *restrict tm, char *restrict buf);
char *px_ctime(const time_t *timer);
char *px_ctime_r(const time_t *timer, char *buf);
struct tm *px_getdate(const char *string);
int px_clock_getcpuclockid(pid_t pid, clockid_t *id);
int px_timer_create(clockid_t clock, struct sigevent *restrict event, px_timer_t *restrict id);
int px_timer_delete(px_timer_t id);
int px_timer_settime(px_timer_t id, int flags, const struct itimerspec *restrict value, struct itimerspec *restrict old);
int px_timer_gettime(px_timer_t id, struct itimerspec *value);
int px_timer_getoverrun(px_timer_t id);

#endif
