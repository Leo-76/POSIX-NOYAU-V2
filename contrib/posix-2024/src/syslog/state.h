#ifndef PX_SYSLOG_STATE_H
#define PX_SYSLOG_STATE_H

struct px_logstate {
    const char *ident;
    int option, facility, mask, fd;
    const char *path;       /* the logger's socket */
};

extern struct px_logstate px_logstate;

void px_log_connect(void);
void px_closelog_keep_ident(void);

#endif
