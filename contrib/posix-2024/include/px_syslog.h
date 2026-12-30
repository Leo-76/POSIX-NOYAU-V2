/* <syslog.h>; every function is prefixed with px_. */
#ifndef PX_SYSLOG_H
#define PX_SYSLOG_H

#include <syslog.h>
#include <stdarg.h>

void px_closelog(void);
void px_openlog(const char *ident, int option, int facility);
int px_setlogmask(int mask);
void px_syslog(int priority, const char *format, ...);

#endif
