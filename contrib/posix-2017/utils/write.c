/* write: send lines to another user's terminal. */
#include "common.h"
#include <utmpx.h>
static volatile sig_atomic_t done;
static void stop(int s) { (void)s; done = 1; }
int main(int argc, char **argv) {
    prog = "write";
    if (argc < 2 || argc > 3) die(1, "usage: write user [terminal]");
    char line[96] = "";
    setutxent();
    struct utmpx *u;
    while ((u = getutxent())) {
        if (u->ut_type != USER_PROCESS || strncmp(u->ut_user, argv[1], sizeof u->ut_user)) continue;
        char name[64], path[80];
        snprintf(name, sizeof name, "%.32s", u->ut_line);
        if (argc == 3 && strcmp(name, argv[2])) continue;
        snprintf(path, sizeof path, "/dev/%s", name);
        struct stat s;
        if (!stat(path, &s) && s.st_mode & S_IWGRP) { snprintf(line, sizeof line, "%s", path); break; }
    }
    endutxent();
    if (!*line) die(1, "%s is not logged in or has messages disabled", argv[1]);
    FILE *to = fopen(line, "w");
    if (!to) die(1, "%s: %s", line, strerror(errno));
    struct passwd *me = getpwuid(getuid());
    const char *tty = ttyname(0);
    time_t t = time(NULL);
    char date[64]; strftime(date, sizeof date, "%c", localtime(&t));
    fprintf(to, "\a\a\r\nMessage from %s (%s) [%s]...\r\n", me ? me->pw_name : "?", tty ? tty + 5 : "?", date);
    fflush(to);
    struct sigaction sa;
    memset(&sa, 0, sizeof sa); sa.sa_handler = stop;
    sigaction(SIGINT, &sa, NULL);
    int c;
    while (!done && (c = getchar()) != EOF) {
        if (c == '\a' || c == '\n' || c == '\t' || isprint(c) || c >= 128) { if (c == '\n') putc('\r', to); putc(c, to); }
        else fprintf(to, "^%c", c ^ 64);
        if (c == '\n') fflush(to);
    }
    fputs("EOT\r\n", to);
    return fclose(to) ? 1 : 0;
}
