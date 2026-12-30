/* ps: process status read from /proc. */
#include "common.h"
typedef struct {
    long pid, ppid, pgid, sid, tty, nice, pri, vsz;
    unsigned long long ticks, start;
    uid_t ruid, euid; gid_t rgid, egid;
    char state, comm[64], *args;
} Proc;
static double uptime_; static long hz, boot;
static char *slurp(const char *path, size_t *len) {
    FILE *f = fopen(path, "r");
    if (!f) return NULL;
    char *s = NULL; size_t n = 0, cap = 0; int c;
    while ((c = getc(f)) != EOF) { if (n + 2 > cap) s = xrealloc(s, cap = cap * 2 + 256); s[n++] = (char)c; }
    fclose(f);
    if (!s) s = xrealloc(NULL, 1);
    s[n] = 0; *len = n;
    return s;
}
static int load(long pid, Proc *p) {
    char path[64]; size_t n;
    memset(p, 0, sizeof *p);
    p->pid = pid;
    snprintf(path, sizeof path, "/proc/%ld/stat", pid);
    char *s = slurp(path, &n);
    if (!s) return 0;
    char *open = strchr(s, '('), *close = strrchr(s, ')');
    if (!open || !close) { free(s); return 0; }
    *close = 0; snprintf(p->comm, sizeof p->comm, "%s", open + 1);
    unsigned long long ut, st, vsize;
    if (sscanf(close + 2, "%c %ld %ld %ld %ld %*d %*u %*u %*u %*u %*u %llu %llu %*d %*d %ld %ld %*d %*d %llu %llu",
               &p->state, &p->ppid, &p->pgid, &p->sid, &p->tty, &ut, &st, &p->pri, &p->nice, &p->start, &vsize) != 11) { free(s); return 0; }
    p->ticks = ut + st; p->vsz = (long)(vsize / 1024);
    free(s);
    snprintf(path, sizeof path, "/proc/%ld/status", pid);
    if ((s = slurp(path, &n))) {
        char *u = strstr(s, "\nUid:"), *g = strstr(s, "\nGid:");
        unsigned a, b;
        if (u && sscanf(u + 5, "%u %u", &a, &b) == 2) p->ruid = a, p->euid = b;
        if (g && sscanf(g + 5, "%u %u", &a, &b) == 2) p->rgid = a, p->egid = b;
        free(s);
    }
    snprintf(path, sizeof path, "/proc/%ld/cmdline", pid);
    if ((s = slurp(path, &n)) && n) {
        for (size_t i = 0; i + 1 < n; i++) if (!s[i] || s[i] == '\n') s[i] = ' ';
        p->args = s;
    } else {
        free(s);
        p->args = xrealloc(NULL, strlen(p->comm) + 3);
        sprintf(p->args, "[%s]", p->comm);
    }
    return 1;
}
static void ttyname_of(long dev, char *out, size_t n) {
    unsigned major = (unsigned)(dev >> 8) & 0xfff, minor = (unsigned)((dev & 0xff) | ((dev >> 12) & 0xfff00));
    if (!dev) snprintf(out, n, "?");
    else if (major == 136) snprintf(out, n, "pts/%u", minor);
    else if (major == 4) snprintf(out, n, minor < 64 ? "tty%u" : "ttyS%u", minor < 64 ? minor : minor - 64);
    else snprintf(out, n, "%u,%u", major, minor);
}
static void duration(unsigned long long secs, int elapsed, char *out, size_t n) {
    unsigned long long d = secs / 86400, h = secs / 3600 % 24, m = secs / 60 % 60, s = secs % 60;
    if (d) snprintf(out, n, "%llu-%02llu:%02llu:%02llu", d, h, m, s);
    else if (h || !elapsed) snprintf(out, n, "%02llu:%02llu:%02llu", h, m, s);
    else snprintf(out, n, "%02llu:%02llu", m, s);
}
static void username(uid_t u, char *out, size_t n) { struct passwd *p = getpwuid(u); if (p) snprintf(out, n, "%s", p->pw_name); else snprintf(out, n, "%u", u); }
static void groupname(gid_t g, char *out, size_t n) { struct group *p = getgrgid(g); if (p) snprintf(out, n, "%s", p->gr_name); else snprintf(out, n, "%u", g); }
static const struct { const char *name, *header; int width; } fields[] = {
    {"ruser", "RUSER", -8}, {"user", "USER", -8}, {"rgroup", "RGROUP", -8}, {"group", "GROUP", -8}, {"pid", "PID", 7}, {"ppid", "PPID", 7},
    {"pgid", "PGID", 7}, {"pcpu", "%CPU", 5}, {"vsz", "VSZ", 8}, {"nice", "NI", 3}, {"etime", "ELAPSED", 11}, {"time", "TIME", 8},
    {"tty", "TT", -8}, {"comm", "COMMAND", -15}, {"args", "COMMAND", -27},
    /* used by -f and -l */
    {"uid", "UID", -8}, {"c", "C", 2}, {"stime", "STIME", 5}, {"state", "S", 1}, {"pri", "PRI", 3}, {"sid", "SID", 7}};
#define NFIELDS (int)(sizeof fields / sizeof *fields)
static void value(const Proc *p, int f, char *out, size_t n) {
    double life = uptime_ - (double)p->start / (double)hz, cpu = (double)p->ticks / (double)hz;
    const char *name = fields[f].name;
#define IS(x) (!strcmp(name, x))
    if (IS("ruser")) username(p->ruid, out, n); else if (IS("user") || IS("uid")) username(p->euid, out, n);
    else if (IS("rgroup")) groupname(p->rgid, out, n); else if (IS("group")) groupname(p->egid, out, n);
    else if (IS("pid")) snprintf(out, n, "%ld", p->pid); else if (IS("ppid")) snprintf(out, n, "%ld", p->ppid);
    else if (IS("pgid")) snprintf(out, n, "%ld", p->pgid); else if (IS("sid")) snprintf(out, n, "%ld", p->sid);
    else if (IS("pcpu")) snprintf(out, n, "%.1f", life > 0 ? 100 * cpu / life : 0);
    else if (IS("c")) snprintf(out, n, "%d", life > 0 ? (int)(100 * cpu / life) : 0);
    else if (IS("vsz")) snprintf(out, n, "%ld", p->vsz); else if (IS("nice")) snprintf(out, n, "%ld", p->nice);
    else if (IS("pri")) snprintf(out, n, "%ld", p->pri); else if (IS("state")) snprintf(out, n, "%c", p->state);
    else if (IS("etime")) duration(life > 0 ? (unsigned long long)life : 0, 1, out, n);
    else if (IS("time")) duration((unsigned long long)cpu, 0, out, n);
    else if (IS("tty")) ttyname_of(p->tty, out, n);
    else if (IS("comm")) snprintf(out, n, "%s", p->comm); else if (IS("args")) snprintf(out, n, "%s", p->args);
    else { time_t t = (time_t)(boot + (long)(p->start / (unsigned long long)hz)); strftime(out, n, time(NULL) - t < 86400 ? "%H:%M" : "%b%d", localtime(&t)); }
}
typedef struct { int field; const char *header; } Col;
static Col cols[64]; static int ncols;
static void column(const char *name, const char *header) {
    for (int i = 0; i < NFIELDS; i++) if (!strcmp(fields[i].name, name)) { if (ncols < 64) cols[ncols++] = (Col){i, header ? header : fields[i].header}; return; }
    die(1, "unknown format specifier: %s", name);
}
static int in_list(const char *list, long v, int kind) {      /* kind: 0 number, 1 user, 2 group, 3 tty */
    char *copy = xstrdup(list), *save;
    int hit = 0;
    for (char *t = strtok_r(copy, ", ", &save); t; t = strtok_r(NULL, ", ", &save)) {
        if (kind == 3) { char name[32]; ttyname_of(v, name, sizeof name); const char *s = !strncmp(t, "/dev/", 5) ? t + 5 : t; hit |= !strcmp(name, s); continue; }
        long id;
        struct passwd *u; struct group *g;
        if (kind == 1 && (u = getpwnam(t))) id = u->pw_uid;
        else if (kind == 2 && (g = getgrnam(t))) id = g->gr_gid;
        else id = atol(t);
        hit |= id == v;
    }
    free(copy);
    return hit;
}
int main(int argc, char **argv) {
    prog = "ps";
    int every = 0, a_flag = 0, d_flag = 0, full = 0, lng = 0, c, custom = 0;
    const char *gsel = NULL, *Gsel = NULL, *psel = NULL, *tsel = NULL, *usel = NULL, *Usel = NULL;
    while ((c = getopt(argc, argv, "aAdefg:G:ln:o:p:t:u:U:")) != -1) {
        switch (c) {
        case 'a': a_flag = 1; break; case 'A': case 'e': every = 1; break; case 'd': d_flag = 1; break;
        case 'f': full = 1; break; case 'l': lng = 1; break; case 'n': break;
        case 'g': gsel = optarg; break; case 'G': Gsel = optarg; break; case 'p': psel = optarg; break;
        case 't': tsel = optarg; break; case 'u': usel = optarg; break; case 'U': Usel = optarg; break;
        case 'o': {
            custom = 1;
            char *s = xstrdup(optarg);
            while (*s) {
                size_t n = strcspn(s, ", =");
                char sepc = s[n];
                s[n] = 0;
                if (sepc == '=') { column(s, s + n + 1); break; }     /* header takes the rest */
                if (n) column(s, NULL);
                if (!sepc) break;
                s += n + 1;
            }
            break;
        }
        default: return 1;
        }
    }
    hz = sysconf(_SC_CLK_TCK);
    FILE *f = fopen("/proc/uptime", "r");
    if (!f || fscanf(f, "%lf", &uptime_) != 1) die(1, "cannot read /proc");
    fclose(f);
    boot = (long)(time(NULL) - (time_t)uptime_);
    if (!custom) {
        if (full) { column("uid", NULL); column("pid", NULL); column("ppid", NULL); column("c", NULL); column("stime", NULL); column("tty", "TTY"); column("time", NULL); column("args", "CMD"); }
        else if (lng) { column("state", NULL); column("uid", NULL); column("pid", NULL); column("ppid", NULL); column("c", NULL); column("pri", NULL); column("nice", NULL); column("vsz", "SZ"); column("tty", "TTY"); column("time", NULL); column("comm", "CMD"); }
        else { column("pid", NULL); column("tty", "TTY"); column("time", NULL); column("comm", "CMD"); }
    }
    int any_header = 0;
    for (int i = 0; i < ncols; i++) any_header |= *cols[i].header != 0;
    if (any_header) for (int i = 0; i < ncols; i++) printf("%*s%c", i == ncols - 1 && fields[cols[i].field].width < 0 ? 0 : fields[cols[i].field].width, cols[i].header, i == ncols - 1 ? '\n' : ' ');
    Proc self;
    load((long)getpid(), &self);
    DIR *dir = opendir("/proc");
    if (!dir) die(1, "cannot read /proc");
    struct dirent *e;
    int shown = 0;
    int selecting = gsel || Gsel || psel || tsel || usel || Usel;
    while ((e = readdir(dir))) {
        if (!isdigit((unsigned char)e->d_name[0])) continue;
        Proc p;
        if (!load(atol(e->d_name), &p)) continue;
        int leader = p.pid == p.sid;
        int ok = every || (a_flag && p.tty && !leader) || (d_flag && !leader) || (gsel && in_list(gsel, p.sid, 0)) || (Gsel && in_list(Gsel, p.rgid, 2)) ||
                 (psel && in_list(psel, p.pid, 0)) || (tsel && in_list(tsel, p.tty, 3)) || (usel && in_list(usel, p.euid, 1)) || (Usel && in_list(Usel, p.ruid, 1));
        if (!every && !a_flag && !d_flag && !selecting) ok = p.euid == self.euid && p.tty == self.tty;
        if (ok) {
            shown++;
            for (int i = 0; i < ncols; i++) {
                char v[4096];
                value(&p, cols[i].field, v, sizeof v);
                int w = fields[cols[i].field].width;
                printf("%*s%c", i == ncols - 1 && w < 0 ? 0 : w, v, i == ncols - 1 ? '\n' : ' ');
            }
        }
        free(p.args);
    }
    closedir(dir);
    finish();
    return shown ? status : 1;
}
