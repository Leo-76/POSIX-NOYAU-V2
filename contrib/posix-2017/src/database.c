/* <pwd.h>, <grp.h> (local files only, no NSS), <syslog.h>. */
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <pwd.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <syslog.h>
#include <time.h>
#include <unistd.h>

/* split "a:b:c" in place into exactly n fields */
static int fields(char *line, char **f, int n) {
    line[strcspn(line, "\n")] = 0;
    for (int i = 0; i < n; i++) {
        f[i] = line;
        char *c = strchr(line, ':');
        if (i == n - 1) return !c;
        if (!c) return 0;
        *c = 0; line = c + 1;
    }
    return 0;
}
static int pwparse(char *line, struct passwd *p) {
    char *f[7];
    if (*line == '#' || !fields(line, f, 7)) return 0;
    p->pw_name = f[0]; p->pw_passwd = f[1]; p->pw_uid = (uid_t)strtoul(f[2], NULL, 10);
    p->pw_gid = (gid_t)strtoul(f[3], NULL, 10); p->pw_gecos = f[4]; p->pw_dir = f[5]; p->pw_shell = f[6];
    return 1;
}
static int pwfind(const char *name, uid_t uid, struct passwd *out, char *buf, size_t n, struct passwd **res) {
    *res = NULL;
    FILE *f = fopen("/etc/passwd", "re");
    if (!f) return errno;
    int err = 0;
    while (fgets(buf, (int)n, f)) {
        if (!strchr(buf, '\n') && !feof(f)) { err = ERANGE; break; }
        if (pwparse(buf, out) && (name ? !strcmp(name, out->pw_name) : out->pw_uid == uid)) { *res = out; break; }
    }
    if (ferror(f)) err = EIO;
    fclose(f);
    return err;
}
int getpwnam_r(const char *name, struct passwd *p, char *b, size_t n, struct passwd **r) { return pwfind(name, 0, p, b, n, r); }
int getpwuid_r(uid_t u, struct passwd *p, char *b, size_t n, struct passwd **r) { return pwfind(NULL, u, p, b, n, r); }
static struct passwd pw; static char pwbuf[4096]; static FILE *pwf;
static struct passwd *pwret(const char *name, uid_t u) {
    struct passwd *r;
    int e = pwfind(name, u, &pw, pwbuf, sizeof pwbuf, &r);
    if (e) errno = e;
    return r;
}
struct passwd *getpwnam(const char *n) { return pwret(n, 0); }
struct passwd *getpwuid(uid_t u) { return pwret(NULL, u); }
void setpwent(void) { if (pwf) rewind(pwf); }
void endpwent(void) { if (pwf) fclose(pwf), pwf = NULL; }
struct passwd *getpwent(void) {
    if (!pwf && !(pwf = fopen("/etc/passwd", "re"))) return NULL;
    while (fgets(pwbuf, sizeof pwbuf, pwf)) if (pwparse(pwbuf, &pw)) return &pw;
    return NULL;
}

/* group: the member pointer array lives in the same buffer, after the text */
static int grparse(char *line, struct group *g, char **mem, size_t max) {
    char *f[4];
    if (*line == '#' || !fields(line, f, 4)) return 0;
    g->gr_name = f[0]; g->gr_passwd = f[1]; g->gr_gid = (gid_t)strtoul(f[2], NULL, 10);
    size_t n = 0;
    for (char *m = f[3]; *m;) {
        if (n + 1 >= max) return -1;
        mem[n++] = m;
        m += strcspn(m, ",");
        if (*m) *m++ = 0;
    }
    mem[n] = NULL;
    g->gr_mem = mem;
    return 1;
}
static int grfind(const char *name, gid_t gid, struct group *out, char *buf, size_t n, struct group **res) {
    *res = NULL;
    size_t text = n / 2, at = (((uintptr_t)buf + text + 7) & ~(uintptr_t)7) - (uintptr_t)buf;
    if (text < 2 || at + sizeof(char *) * 2 > n) return ERANGE;
    FILE *f = fopen("/etc/group", "re");
    if (!f) return errno;
    int err = 0;
    while (fgets(buf, (int)text, f)) {
        if (!strchr(buf, '\n') && !feof(f)) { err = ERANGE; break; }
        int r = grparse(buf, out, (char **)(void *)(buf + at), (n - at) / sizeof(char *));
        if (r < 0) { err = ERANGE; break; }
        if (r && (name ? !strcmp(name, out->gr_name) : out->gr_gid == gid)) { *res = out; break; }
    }
    fclose(f);
    return err;
}
int getgrnam_r(const char *name, struct group *g, char *b, size_t n, struct group **r) { return grfind(name, 0, g, b, n, r); }
int getgrgid_r(gid_t id, struct group *g, char *b, size_t n, struct group **r) { return grfind(NULL, id, g, b, n, r); }
static struct group gr; static _Alignas(8) char grbuf[16384]; static FILE *grf;
static struct group *grret(const char *name, gid_t id) {
    struct group *r;
    int e = grfind(name, id, &gr, grbuf, sizeof grbuf, &r);
    if (e) errno = e;
    return r;
}
struct group *getgrnam(const char *n) { return grret(n, 0); }
struct group *getgrgid(gid_t g) { return grret(NULL, g); }
void setgrent(void) { if (grf) rewind(grf); }
void endgrent(void) { if (grf) fclose(grf), grf = NULL; }
struct group *getgrent(void) {
    if (!grf && !(grf = fopen("/etc/group", "re"))) return NULL;
    while (fgets(grbuf, 8192, grf))
        if (grparse(grbuf, &gr, (char **)(void *)(grbuf + 8192), 1024) > 0) return &gr;
    return NULL;
}

/* syslog */
static int logfd = -1, logopt, logfac = LOG_USER, logmask = 0xff;
static const char *ident;
void openlog(const char *id, int opt, int facility) {
    ident = id; logopt = opt; if (facility) logfac = facility;
    if (logfd < 0) logfd = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
}
void closelog(void) { if (logfd >= 0) close(logfd); logfd = -1; ident = NULL; }
int setlogmask(int m) { int old = logmask; if (m) logmask = m; return old; }
void syslog(int prio, const char *fmt, ...) {
    int saved = errno;
    if (!(LOG_MASK(prio & 7) & logmask)) return;
    if (!(prio & ~7)) prio |= logfac;
    char msg[1024], line[1200], when[32];
    size_t o = 0;
    char f2[1024];                         /* expand %m */
    for (const char *p = fmt; *p && o + 2 < sizeof f2; p++) {
        if (p[0] == '%' && p[1] == 'm') { o += (size_t)snprintf(f2 + o, sizeof f2 - o, "%s", strerror(saved)); if (o >= sizeof f2) o = sizeof f2 - 1; p++; }
        else if (p[0] == '%' && p[1] == '%') f2[o++] = *p++, f2[o++] = *p;
        else f2[o++] = *p;
    }
    f2[o] = 0;
    va_list ap; va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, f2, ap);
    va_end(ap);
    time_t now = time(NULL); struct tm tm; localtime_r(&now, &tm);
    strftime(when, sizeof when, "%b %e %H:%M:%S", &tm);
    char pid[24] = "";
    if (logopt & LOG_PID) snprintf(pid, sizeof pid, "[%ld]", (long)getpid());
    int head = snprintf(line, sizeof line, "<%d>%s ", prio, when);
    int n = snprintf(line + head, sizeof line - (size_t)head, "%s%s: %s", ident ? ident : "syslog", pid, msg);
    if (logfd < 0) openlog(ident, logopt | LOG_NDELAY, 0);
    struct sockaddr_un a = {.sun_family = AF_UNIX, .sun_path = "/dev/log"};
    ssize_t sent = sendto(logfd, line, (size_t)(head + n) < sizeof line ? (size_t)(head + n) : sizeof line - 1, MSG_NOSIGNAL,
                          (struct sockaddr *)&a, sizeof a);
    if (sent < 0 && (logopt & LOG_CONS)) {
        int c = open("/dev/console", O_WRONLY | O_NOCTTY);
        if (c >= 0) { dprintf(c, "%s\r\n", line + head); close(c); }
    }
    if (logopt & LOG_PERROR) dprintf(2, "%s\n", line + head);
    errno = saved;
}
