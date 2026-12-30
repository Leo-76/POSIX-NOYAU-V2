/* ipcs: list System V message queues, shared memory segments and semaphore sets (from /proc). */
#include "common.h"
static void user(unsigned u, char *out) { struct passwd *p = getpwuid(u); if (p) snprintf(out, 32, "%s", p->pw_name); else snprintf(out, 32, "%u", u); }
static void group(unsigned g, char *out) { struct group *p = getgrgid(g); if (p) snprintf(out, 32, "%s", p->gr_name); else snprintf(out, 32, "%u", g); }
static void list(const char *path, char type, const char *title) {
    printf("%s:\n", title);
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[512];
    if (fgets(line, sizeof line, f))             /* header */
        while (fgets(line, sizeof line, f)) {
            long key, id; unsigned perms, uid, gid;
            int ok = type == 'q' ? sscanf(line, "%ld %ld %o %*s %*s %*s %*s %u %u", &key, &id, &perms, &uid, &gid) == 5
                   : type == 'm' ? sscanf(line, "%ld %ld %o %*s %*s %*s %*s %u %u", &key, &id, &perms, &uid, &gid) == 5
                                 : sscanf(line, "%ld %ld %o %*s %u %u", &key, &id, &perms, &uid, &gid) == 5;
            if (!ok) continue;
            char mode[12], u[32], g[32];
            strcpy(mode, "-----------");
            for (int k = 0; k < 9; k++) if (perms & (0400 >> k)) mode[2 + k] = "rw-"[k % 3];
            user(uid, u); group(gid, g);
            printf("%c %8ld 0x%08lx %s %8s %8s\n", type, id, (unsigned long)key & 0xffffffffUL, mode, u, g);
        }
    fclose(f);
}
int main(int argc, char **argv) {
    prog = "ipcs";
    int c, q = 0, m = 0, s = 0;
    while ((c = getopt(argc, argv, "qmsabcopt")) != -1) { if (c == 'q') q = 1; else if (c == 'm') m = 1; else if (c == 's') s = 1; else if (c == '?') return 1; }
    if (!q && !m && !s) q = m = s = 1;
    time_t now = time(NULL);
    char date[64]; strftime(date, sizeof date, "%a %b %e %H:%M:%S %Z %Y", localtime(&now));
    printf("IPC status from /proc/sysvipc as of %s\n", date);
    puts("T       ID        KEY        MODE    OWNER    GROUP");
    if (q) list("/proc/sysvipc/msg", 'q', "Message Queues");
    if (m) list("/proc/sysvipc/shm", 'm', "Shared Memory");
    if (s) list("/proc/sysvipc/sem", 's', "Semaphores");
    return finish();
}
