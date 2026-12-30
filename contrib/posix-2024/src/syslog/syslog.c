/* syslog - POSIX.1-2024, <syslog.h> */
#include "px_syslog.h"
#include <syslog.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include "state.h"

void px_syslog(int priority, const char *format, ...)
{
    static const char *const month[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    int saved = errno, head, start, n;
    char fmt[1024], msg[2048];
    const char *ident = px_logstate.ident ? px_logstate.ident : "";
    time_t now = time(NULL);
    struct tm tm;
    size_t len = 0;
    va_list ap;

    if ((priority & ~(LOG_PRIMASK | LOG_FACMASK)) != 0 || !(px_logstate.mask & LOG_MASK(priority & LOG_PRIMASK)))
        return;
    if ((priority & LOG_FACMASK) == 0)
        priority |= px_logstate.facility;

    /* %m stands for the message of the current error */
    for (const char *p = format; *p != '\0' && len + 1 < sizeof fmt; p++) {
        if (p[0] == '%' && p[1] == 'm') {
            for (const char *e = strerror(saved); *e != '\0' && len + 2 < sizeof fmt; e++) {
                if (*e == '%')
                    fmt[len++] = '%';
                fmt[len++] = *e;
            }
            p++;
        } else {
            if (p[0] == '%' && p[1] == '%' && len + 2 < sizeof fmt)
                fmt[len++] = *p++;
            fmt[len++] = *p;
        }
    }
    fmt[len] = '\0';

    localtime_r(&now, &tm);
    head = snprintf(msg, sizeof msg, "<%d>%s %2d %02d:%02d:%02d ", priority, month[tm.tm_mon],
                    tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    start = head;
    if (px_logstate.option & LOG_PID)
        head += snprintf(msg + head, sizeof msg - (size_t)head, "%s[%ld]: ", ident, (long)getpid());
    else if (*ident != '\0')
        head += snprintf(msg + head, sizeof msg - (size_t)head, "%s: ", ident);
    if ((size_t)head >= sizeof msg)
        head = sizeof msg - 1;
    va_start(ap, format);
    n = vsnprintf(msg + head, sizeof msg - (size_t)head, fmt, ap);
    va_end(ap);
    if (n < 0)
        return;
    n += head;
    if ((size_t)n >= sizeof msg)
        n = sizeof msg - 1;

    if (px_logstate.option & LOG_PERROR)
        dprintf(STDERR_FILENO, "%s\n", msg + start);
    if (px_logstate.fd < 0)
        px_log_connect();
    if (px_logstate.fd < 0 || send(px_logstate.fd, msg, (size_t)n, MSG_NOSIGNAL) < 0) {
        px_closelog_keep_ident();
        px_log_connect();
        if ((px_logstate.fd < 0 || send(px_logstate.fd, msg, (size_t)n, MSG_NOSIGNAL) < 0)
            && (px_logstate.option & LOG_CONS)) {
            FILE *console = fopen("/dev/console", "we");

            if (console != NULL) {
                fprintf(console, "%s\n", msg + start);
                fclose(console);
            }
        }
    }
    errno = saved;
}
