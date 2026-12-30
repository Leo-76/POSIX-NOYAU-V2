/* df: free space of mounted file systems (POSIX -P output format). */
#include "common.h"
#include <sys/statvfs.h>
static int kilo, portable;
static unsigned long long unit;
typedef struct { char dev[256], dir[PATH_MAX]; } Mount;
static void unescape(char *s) {               /* \040 in /proc/mounts */
    char *o = s;
    while (*s) if (*s == '\\' && isdigit((unsigned char)s[1])) { *o++ = (char)strtol(s + 1, NULL, 8); s += 4; } else *o++ = *s++;
    *o = 0;
}
static void show(const Mount *m) {
    struct statvfs v;
    if (statvfs(m->dir, &v)) { warn(m->dir); return; }
    unsigned long long f = v.f_frsize ? v.f_frsize : v.f_bsize;
    unsigned long long total = (v.f_blocks * f + unit - 1) / unit, used = ((v.f_blocks - v.f_bfree) * f + unit - 1) / unit, avail = v.f_bavail * f / unit;
    unsigned long long base = used + avail, pct = base ? (used * 100 + base - 1) / base : 0;
    if (portable) printf("%s %llu %llu %llu %llu%% %s\n", m->dev, total, used, avail, pct, m->dir);
    else printf("%-20s %10llu %10llu %10llu %3llu%% %s\n", m->dev, total, used, avail, pct, m->dir);
}
int main(int argc, char **argv) {
    prog = "df";
    int c, total = 0;
    while ((c = getopt(argc, argv, "kPt")) != -1) { if (c == 'k') kilo = 1; else if (c == 'P') portable = 1; else if (c == 't') total = 1; else return 1; }
    (void)total;
    unit = kilo ? 1024 : 512;
    FILE *f = fopen("/proc/mounts", "r");
    if (!f) die(1, "cannot read the mount table");
    Mount *m = NULL; size_t n = 0, cap = 0;
    Mount one;
    while (fscanf(f, "%255s %4095s %*s %*s %*s %*s", one.dev, one.dir) == 2) {
        unescape(one.dev); unescape(one.dir);
        if (n == cap) m = xrealloc(m, (cap = cap * 2 + 32) * sizeof *m);
        m[n++] = one;
    }
    fclose(f);
    if (portable) printf("Filesystem %s Used Available Capacity Mounted on\n", kilo ? "1024-blocks" : "512-blocks");
    else printf("%-20s %10s %10s %10s %4s %s\n", "Filesystem", kilo ? "1K-blocks" : "512-blocks", "Used", "Available", "Use%", "Mounted on");
    if (optind == argc) {
        for (size_t i = 0; i < n; i++) {
            struct statvfs v;
            int hidden = 0;
            for (size_t k = i + 1; k < n; k++) if (!strcmp(m[k].dir, m[i].dir)) hidden = 1;
            if (!hidden && !statvfs(m[i].dir, &v) && v.f_blocks) show(&m[i]);
        }
    } else for (int a = optind; a < argc; a++) {
        char *real = realpath(argv[a], NULL);
        if (!real) { warn(argv[a]); continue; }
        size_t best = 0; const Mount *found = NULL;
        for (size_t i = 0; i < n; i++) {
            size_t l = strlen(m[i].dir);
            int under = !strcmp(m[i].dir, "/") || (!strncmp(real, m[i].dir, l) && (real[l] == '/' || !real[l]));
            if (!strcmp(m[i].dev, argv[a])) { found = &m[i]; break; }
            if (under && l >= best) best = l, found = &m[i];
        }
        if (found) show(found);
        free(real);
    }
    return finish();
}
