/* who: users logged in, from the utmp database. */
#include "common.h"
#include <utmpx.h>
#ifndef RUN_LVL            /* record types outside POSIX */
#define RUN_LVL 1
#endif
int utmpxname(const char *file);
int main(int argc, char **argv) {
    prog = "who";
    int c, users = 0, boot = 0, dead = 0, login = 0, proc = 0, clock = 0, level = 0, state = 0, idle = 0, quick = 0, me = 0, header = 0, shortf = 0;
    while ((c = getopt(argc, argv, "abdHlmpqrstTu")) != -1) {
        switch (c) {
        case 'a': boot = dead = login = proc = clock = level = users = state = idle = 1; break;
        case 'b': boot = 1; break; case 'd': dead = 1; break; case 'H': header = 1; break; case 'l': login = 1; break;
        case 'm': me = 1; break; case 'p': proc = 1; break; case 'q': quick = 1; break; case 'r': level = 1; break;
        case 's': shortf = 1; break; case 't': clock = 1; break; case 'T': state = 1; break; case 'u': idle = 1; users = 1; break;
        default: return 1;
        }
    }
    (void)shortf;
    if (argc - optind == 2) me = 1;                  /* who am i */
    else if (argc - optind == 1 && !utmpxname(argv[optind])) {}
    if (!boot && !dead && !login && !proc && !clock && !level) users = 1;
    const char *mine = ttyname(0);
    if (mine && !strncmp(mine, "/dev/", 5)) mine += 5;
    int count = 0;
    if (header && !quick) printf("%-10s %s%-12s %-16s%s\n", "NAME", state ? "S " : "", "LINE", "TIME", idle ? " IDLE     PID" : "");
    setutxent();
    struct utmpx *u;
    while ((u = getutxent())) {
        int want = (u->ut_type == USER_PROCESS && users) || (u->ut_type == BOOT_TIME && boot) || (u->ut_type == DEAD_PROCESS && dead) ||
                   (u->ut_type == LOGIN_PROCESS && login) || (u->ut_type == INIT_PROCESS && proc) || (u->ut_type == NEW_TIME && clock) || (u->ut_type == RUN_LVL && level);
        if (!want) continue;
        char name[33], line[33];
        snprintf(name, sizeof name, "%.32s", u->ut_user); snprintf(line, sizeof line, "%.32s", u->ut_line);
        if (me && (!mine || strcmp(line, mine))) continue;
        if (quick) { if (u->ut_type == USER_PROCESS) printf("%s ", name), count++; continue; }
        char date[32]; time_t t = u->ut_tv.tv_sec;
        strftime(date, sizeof date, "%b %e %H:%M", localtime(&t));
        if (u->ut_type == BOOT_TIME) strcpy(name, ""), strcpy(line, "system boot");
        if (u->ut_type == RUN_LVL) strcpy(name, ""), snprintf(line, sizeof line, "run-level %c", u->ut_pid & 0xff);
        printf("%-10s ", name);
        char tty[64]; snprintf(tty, sizeof tty, "/dev/%s", line);
        struct stat s;
        int have = !stat(tty, &s);
        if (state) printf("%c ", !have ? '?' : s.st_mode & S_IWGRP ? '+' : '-');
        printf("%-12s %s", line, date);
        if (idle && u->ut_type == USER_PROCESS) {
            long quiet = have ? (long)(time(NULL) - s.st_atime) : -1;
            if (quiet < 0) printf("   ?  "); else if (quiet < 60) printf("   .  "); else if (quiet >= 86400) printf("  old "); else printf(" %02ld:%02ld", quiet / 3600, quiet / 60 % 60);
            printf(" %8ld", (long)u->ut_pid);
        }
        putchar('\n');
    }
    endutxent();
    if (quick) printf("\n# users=%d\n", count);
    return finish();
}
