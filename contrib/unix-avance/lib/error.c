#include "apue.h"
#include <syslog.h>

int log_to_stderr;

/* Format the message, append strerror(error) when asked, emit it. */
static void emit(int use_errno, int error, int priority, const char *fmt, va_list ap)
{
    char buf[MAXLINE];
    vsnprintf(buf, sizeof buf - 1, fmt, ap);
    if (use_errno) {
        size_t n = strlen(buf);
        snprintf(buf + n, sizeof buf - 1 - n, ": %s", strerror(error));
    }
    if (priority >= 0 && !log_to_stderr) {
        syslog(priority, "%s", buf);
    } else {
        strcat(buf, "\n");
        fflush(stdout);
        fputs(buf, stderr);
        fflush(NULL);
    }
}

#define REPORT(use, err, prio) do { va_list ap; va_start(ap, fmt); \
    emit(use, err, prio, fmt, ap); va_end(ap); } while (0)

void err_ret(const char *fmt, ...)  { REPORT(1, errno, -1); }
void err_msg(const char *fmt, ...)  { REPORT(0, 0, -1); }
void err_sys(const char *fmt, ...)  { REPORT(1, errno, -1); exit(1); }
void err_quit(const char *fmt, ...) { REPORT(0, 0, -1); exit(1); }
void err_dump(const char *fmt, ...) { REPORT(1, errno, -1); abort(); }
void err_exit(int error, const char *fmt, ...) { REPORT(1, error, -1); exit(1); }
void err_cont(int error, const char *fmt, ...) { REPORT(1, error, -1); }

void log_open(const char *ident, int option, int facility)
{
    if (!log_to_stderr)
        openlog(ident, option, facility);
}
void log_msg(const char *fmt, ...)  { REPORT(0, 0, LOG_ERR); }
void log_ret(const char *fmt, ...)  { REPORT(1, errno, LOG_ERR); }
void log_sys(const char *fmt, ...)  { REPORT(1, errno, LOG_ERR); exit(2); }
void log_quit(const char *fmt, ...) { REPORT(0, 0, LOG_ERR); exit(2); }
void log_exit(int error, const char *fmt, ...) { REPORT(1, error, LOG_ERR); exit(2); }
