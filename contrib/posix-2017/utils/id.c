#include "common.h"
static void user(uid_t u, int name) { struct passwd *p = name ? getpwuid(u) : NULL; if (p) printf("%s", p->pw_name); else printf("%u", (unsigned)u); }
static void group(gid_t g, int name) { struct group *p = name ? getgrgid(g) : NULL; if (p) printf("%s", p->gr_name); else printf("%u", (unsigned)g); }
static void named(const char *key, uid_t id, int isgroup) {
    const char *n = NULL;
    if (isgroup) { struct group *g = getgrgid(id); if (g) n = g->gr_name; } else { struct passwd *p = getpwuid(id); if (p) n = p->pw_name; }
    printf("%s=%u", key, (unsigned)id);
    if (n) printf("(%s)", n);
}
int main(int argc, char **argv) {
    prog = "id";
    int mode = 0, name = 0, real = 0, c;
    while ((c = getopt(argc, argv, "Ggunr")) != -1) { if (c == 'n') name = 1; else if (c == 'r') real = 1; else if (c == '?') return 1; else mode = c; }
    NEXT(argv, argc);
    uid_t ru = getuid(), eu = geteuid(); gid_t rg = getgid(), eg = getegid();
    gid_t list[1024]; int n = 0;
    if (argc) {
        struct passwd *p = getpwnam(argv[0]);
        if (!p) die(1, "%s: no such user", argv[0]);
        ru = eu = p->pw_uid; rg = eg = p->pw_gid;
        list[n++] = rg;
        setgrent();
        for (struct group *g; (g = getgrent());)
            for (char **m = g->gr_mem; *m; m++) if (!strcmp(*m, argv[0]) && g->gr_gid != rg && n < 1024) list[n++] = g->gr_gid;
        endgrent();
    } else n = getgroups(1024, list);
    if (mode == 'u') user(real ? ru : eu, name);
    else if (mode == 'g') group(real ? rg : eg, name);
    else if (mode == 'G') {
        group(rg, name);
        if (eg != rg) { putchar(' '); group(eg, name); }
        for (int i = 0; i < n; i++) if (list[i] != rg && list[i] != eg) { putchar(' '); group(list[i], name); }
    } else {
        named("uid", ru, 0); putchar(' '); named("gid", rg, 1);
        if (eu != ru) { putchar(' '); named("euid", eu, 0); }
        if (eg != rg) { putchar(' '); named("egid", eg, 1); }
        printf(" groups=");
        for (int i = -1; i < n; i++) {
            gid_t g = i < 0 ? rg : list[i];
            if (i >= 0 && g == rg) continue;
            if (i >= 0) putchar(',');
            struct group *p = getgrgid(g);
            printf("%u", (unsigned)g); if (p) printf("(%s)", p->gr_name);
        }
    }
    putchar('\n');
    return finish();
}
