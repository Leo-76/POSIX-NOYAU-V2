/* logger: write a message to the system log. */
#include "common.h"
#include <syslog.h>
int main(int argc, char **argv) {
    prog = "logger";
    int i = 1, pid = 0;
    const char *tag = NULL;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (!strcmp(argv[i], "-i")) pid = LOG_PID; else if (!strcmp(argv[i], "-t") && i + 1 < argc) tag = argv[++i];
        else if (!strcmp(argv[i], "--")) { i++; break; } else die(1, "usage: logger [-i] [-t tag] string...");
    }
    if (!tag) { struct passwd *u = getpwuid(getuid()); tag = u ? u->pw_name : "logger"; }
    openlog(tag, pid, LOG_USER);
    if (i == argc) {
        char *line = NULL; size_t cap = 0; ssize_t n;
        while ((n = getline(&line, &cap, stdin)) >= 0) { if (n && line[n - 1] == '\n') line[n - 1] = 0; syslog(LOG_NOTICE, "%s", line); }
        free(line);
    } else {
        char *msg = NULL; size_t len = 0;
        FILE *m = open_memstream(&msg, &len);
        for (; i < argc; i++) fprintf(m, "%s%s", argv[i], i + 1 < argc ? " " : "");
        fclose(m);
        syslog(LOG_NOTICE, "%s", msg);
    }
    closelog();
    return 0;
}
