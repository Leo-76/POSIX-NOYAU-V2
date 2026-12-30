/* pax: portable archive interchange: ustar, pax and cpio formats; list, read, write and copy modes. */
#include "common.h"
#include <utime.h>
static int rflag, wflag, vflag, kflag, uflag, nflag, dflag, cflag, follow_all, follow_args;
static const char *format = "ustar", *archive;
static char **patterns; static int npat; static int *used;
static char *subs[32]; static int nsubs;
typedef struct { char *name, *link; mode_t mode; uid_t uid; gid_t gid; unsigned long long size; time_t mtime; char type; dev_t rdev; char uname[33], gname[33]; } Entry;

/* -s /regex/replacement/[gp]; returns 0 if the name became empty */
static int substitute(char *name, size_t cap) {
    for (int i = 0; i < nsubs; i++) {
        const char *s = subs[i]; char d = *s++;
        char re_src[512], rep[512]; size_t k = 0;
        while (*s && *s != d && k < 511) { if (*s == '\\' && s[1] == d) s++; re_src[k++] = *s++; }
        re_src[k] = 0; if (*s) s++;
        k = 0; while (*s && *s != d && k < 511) { if (*s == '\\' && s[1] == d) s++; rep[k++] = *s++; }
        rep[k] = 0; if (*s) s++;
        int global = !!strchr(s, 'g'), show = !!strchr(s, 'p');
        regex_t re;
        if (regcomp(&re, re_src, 0)) die(1, "bad substitution: %s", subs[i]);
        char out[PATH_MAX]; size_t o = 0; const char *p = name; regmatch_t m[10]; int hit = 0;
        while (!regexec(&re, p, 10, m, p != name ? REG_NOTBOL : 0)) {
            o += (size_t)snprintf(out + o, sizeof out - o, "%.*s", (int)m[0].rm_so, p);
            for (const char *r = rep; *r && o < sizeof out - 1; r++) {
                int g = -1;
                if (*r == '&') g = 0; else if (*r == '\\' && isdigit((unsigned char)r[1])) g = *++r - '0'; else { if (*r == '\\' && r[1]) r++; out[o++] = *r; continue; }
                if (m[g].rm_so >= 0) o += (size_t)snprintf(out + o, sizeof out - o, "%.*s", (int)(m[g].rm_eo - m[g].rm_so), p + m[g].rm_so);
            }
            hit = 1;
            int empty = m[0].rm_eo == m[0].rm_so;
            p += m[0].rm_eo;
            if (!global || !*p) break;
            if (empty) out[o++] = *p++;
        }
        regfree(&re);
        if (!hit) continue;
        snprintf(out + o, sizeof out - o, "%s", p);
        if (show) fprintf(stderr, "%s >> %s\n", name, out);
        snprintf(name, cap, "%s", out);
        break;
    }
    return *name != 0;
}
static int selected(const char *name) {
    if (!npat) return 1;
    for (int i = 0; i < npat; i++) {
        if (nflag && used[i]) continue;
        int hit = !fnmatch(patterns[i], name, 0);
        if (!hit && !dflag) {                     /* a directory pattern selects its contents */
            char *copy = xstrdup(name);
            for (char *s = strrchr(copy, '/'); s && !hit; s = strrchr(copy, '/')) { *s = 0; hit = !fnmatch(patterns[i], copy, 0); }
            free(copy);
        }
        if (hit) { used[i] = 1; return !cflag; }
    }
    return cflag;
}
static void listing(const Entry *e) {
    if (!vflag) { puts(e->name); return; }
    char m[11] = "?rwxrwxrwx", date[32], owner[40], group[40];
    m[0] = e->type == '5' ? 'd' : e->type == '2' ? 'l' : e->type == '6' ? 'p' : e->type == '3' ? 'c' : e->type == '4' ? 'b' : '-';
    for (int i = 0; i < 9; i++) if (!(e->mode & (0400u >> i))) m[i + 1] = '-';
    strftime(date, sizeof date, "%b %e %H:%M %Y", localtime(&e->mtime));
    snprintf(owner, sizeof owner, "%s", e->uname); snprintf(group, sizeof group, "%s", e->gname);
    if (!*owner) snprintf(owner, sizeof owner, "%u", e->uid);
    if (!*group) snprintf(group, sizeof group, "%u", e->gid);
    printf("%s 1 %-8s %-8s %8llu %s %s", m, owner, group, e->size, date, e->name);
    if (e->type == '2') printf(" -> %s", e->link); else if (e->type == '1') printf(" == %s", e->link);
    putchar('\n');
}

/* ---- writing ---- */
static FILE *out; static unsigned long long written;
static void emit(const void *p, size_t n) { if (fwrite(p, 1, n, out) != n) die(1, "write error"); written += n; }
static void pad(size_t block) { static const char zero[512]; while (written % block) emit(zero, block - written % block > 512 ? 512 : block - written % block); }
static void octal(char *f, int n, unsigned long long v) { snprintf(f, (size_t)n, "%0*llo", n - 1, v); }
static void ustar_header(const char *name, const char *prefix, const Entry *e, char type, unsigned long long size) {
    char h[512] = {0};
    memcpy(h, name, strnlen(name, 100));
    octal(h + 100, 8, e->mode & 07777); octal(h + 108, 8, e->uid & 07777777); octal(h + 116, 8, e->gid & 07777777);
    octal(h + 124, 12, size); octal(h + 136, 12, (unsigned long long)e->mtime);
    h[156] = type;
    if (e->link) memcpy(h + 157, e->link, strnlen(e->link, 100));
    memcpy(h + 257, "ustar", 6); memcpy(h + 263, "00", 2);
    memcpy(h + 265, e->uname, strnlen(e->uname, 31)); memcpy(h + 297, e->gname, strnlen(e->gname, 31));
    if (type == '3' || type == '4') { octal(h + 329, 8, (e->rdev >> 8) & 0xfff); octal(h + 337, 8, e->rdev & 0xff); }
    if (prefix) memcpy(h + 345, prefix, strnlen(prefix, 155));
    memset(h + 148, ' ', 8);
    unsigned sum = 0; for (int i = 0; i < 512; i++) sum += (unsigned char)h[i];
    snprintf(h + 148, 8, "%06o", sum); h[155] = ' ';
    emit(h, 512);
}
static void record(FILE *f, const char *key, const char *value) {
    size_t base = strlen(key) + strlen(value) + 3, len = base + 1;
    while (len != base + (size_t)snprintf(NULL, 0, "%zu", len)) len = base + (size_t)snprintf(NULL, 0, "%zu", len);
    fprintf(f, "%zu %s=%s\n", len, key, value);
}
static int write_header(Entry *e) {
    if (!strcmp(format, "cpio")) {
        static unsigned ino;
        char h[80];
        unsigned type = e->type == '5' ? 040000 : e->type == '2' ? 0120000 : e->type == '6' ? 010000 : e->type == '3' ? 020000 : e->type == '4' ? 060000 : 0100000;
        unsigned long long size = e->type == '2' ? strlen(e->link) : e->size;
        if (size > 077777777777ULL) { fprintf(stderr, "pax: %s: too large for cpio\n", e->name); status = 1; return -1; }
        snprintf(h, sizeof h, "070707%06o%06o%06o%06o%06o%06o%06o%011llo%06o%011llo", 1, ++ino & 0777777, type | (e->mode & 07777), e->uid & 0777777, e->gid & 0777777,
                 e->type == '5' ? 2 : 1, (unsigned)e->rdev & 0777777, (unsigned long long)e->mtime, (unsigned)strlen(e->name) + 1, size);
        emit(h, 76); emit(e->name, strlen(e->name) + 1);
        if (e->type == '2') emit(e->link, size);
        return 0;
    }
    char name[PATH_MAX + 2], prefix[156] = "", shortname[101];
    snprintf(name, sizeof name, "%s%s", e->name, e->type == '5' ? "/" : "");
    size_t n = strlen(name);
    const char *tail = name;
    int fits = n <= 100;
    if (!fits) for (char *s = strchr(name, '/'); s; s = strchr(s + 1, '/')) {
        if (s - name <= 155 && strlen(s + 1) <= 100 && s[1]) { memcpy(prefix, name, (size_t)(s - name)); prefix[s - name] = 0; tail = s + 1; fits = 1; break; }
    }
    int long_link = e->link && strlen(e->link) > 100;
    if (!strcmp(format, "pax") && (!fits || long_link || e->size > 077777777777ULL)) {
        char *x = NULL; size_t xl = 0;
        FILE *m = open_memstream(&x, &xl);
        if (!fits) record(m, "path", name);
        if (long_link) record(m, "linkpath", e->link);
        if (e->size > 077777777777ULL) { char v[32]; snprintf(v, sizeof v, "%llu", e->size); record(m, "size", v); }
        fclose(m);
        ustar_header("PaxHeaders/x", NULL, e, 'x', xl);
        emit(x, xl); pad(512); free(x);
        if (!fits) { snprintf(shortname, sizeof shortname, "%.100s", name); tail = shortname; fits = 1; }
    } else if (!fits || long_link || e->size > 077777777777ULL) { fprintf(stderr, "pax: %s: name or size too long for ustar\n", e->name); status = 1; return -1; }
    ustar_header(tail, *prefix ? prefix : NULL, e, e->type, e->type == '0' ? e->size : 0);
    return 0;
}

/* ---- source files (write and copy modes) ---- */
typedef struct Link { dev_t d; ino_t i; char *name; struct Link *next; } Link;
static Link *links;
static const char *destination; static dev_t out_dev; static ino_t out_ino;
static void make_parents(char *path) {
    for (char *s = strchr(path + 1, '/'); s; s = strchr(s + 1, '/')) { *s = 0; mkdir(path, 0777); *s = '/'; }
}
static void set_attributes(const char *path, const Entry *e) {
    if (e->type != '2') { chmod(path, e->mode & 0777); struct utimbuf t = {time(NULL), e->mtime}; utime(path, &t); }
}
static int newer_exists(const char *path, time_t mtime) {
    struct stat s;
    if (lstat(path, &s)) return 0;
    return kflag || (uflag && s.st_mtime >= mtime);
}
static void add_file(const char *path, int top) {
    struct stat s;
    if ((follow_all || (follow_args && top)) ? stat(path, &s) : lstat(path, &s)) { warn(path); return; }
    if (out_ino && s.st_ino == out_ino && s.st_dev == out_dev) return;
    char name[PATH_MAX];
    snprintf(name, sizeof name, "%s", path);
    Entry e = {0};
    e.mode = s.st_mode; e.uid = s.st_uid; e.gid = s.st_gid; e.mtime = s.st_mtime; e.rdev = s.st_rdev;
    struct passwd *u = getpwuid(s.st_uid); struct group *g = getgrgid(s.st_gid);
    if (u) snprintf(e.uname, sizeof e.uname, "%s", u->pw_name);
    if (g) snprintf(e.gname, sizeof e.gname, "%s", g->gr_name);
    char target[PATH_MAX];
    if (S_ISDIR(s.st_mode)) e.type = '5';
    else if (S_ISLNK(s.st_mode)) { ssize_t n = readlink(path, target, sizeof target - 1); if (n < 0) { warn(path); return; } target[n] = 0; e.type = '2'; e.link = target; }
    else if (S_ISFIFO(s.st_mode)) e.type = '6';
    else if (S_ISCHR(s.st_mode)) e.type = '3';
    else if (S_ISBLK(s.st_mode)) e.type = '4';
    else if (S_ISREG(s.st_mode)) e.type = '0', e.size = (unsigned long long)s.st_size;
    else return;
    int keep = substitute(name, sizeof name);
    if (keep && strcmp(name, ".")) {
        e.name = name;
        if (e.type == '0' && s.st_nlink > 1 && strcmp(format, "cpio")) {
            Link *l = links; while (l && (l->d != s.st_dev || l->i != s.st_ino)) l = l->next;
            if (l) e.type = '1', e.link = l->name, e.size = 0;
            else { l = xrealloc(NULL, sizeof *l); *l = (Link){s.st_dev, s.st_ino, xstrdup(name), links}; links = l; }
        }
        if (destination) {                       /* copy mode */
            char to[PATH_MAX * 2];
            const char *rel = name; while (*rel == '/') rel++;
            snprintf(to, sizeof to, "%s/%s", destination, rel);
            if (vflag) fprintf(stderr, "%s\n", name);
            make_parents(to);
            if (e.type == '5') { if (mkdir(to, 0777) && errno != EEXIST) warn(to); }
            else if (!newer_exists(to, e.mtime)) {
                unlink(to);
                if (e.type == '1') { char src[PATH_MAX * 2]; snprintf(src, sizeof src, "%s/%s", destination, e.link); if (link(src, to)) warn(to); }
                else if (e.type == '2') { if (symlink(e.link, to)) warn(to); }
                else if (e.type == '6') { if (mkfifo(to, e.mode & 0777)) warn(to); }
                else if (e.type == '0') {
                    FILE *in = fopen(path, "r"), *o = in ? fopen(to, "w") : NULL;
                    int c; if (o) while ((c = getc(in)) != EOF) putc(c, o);
                    if (!in || !o) warn(to);
                    if (in) fclose(in);
                    if (o && fclose(o)) warn(to);
                }
            }
            set_attributes(to, &e);
        } else {
            FILE *in = NULL;
            if (e.type == '0' && !(in = fopen(path, "r"))) { warn(path); return; }
            if (!write_header(&e)) {
                if (vflag) fprintf(stderr, "%s\n", name);
                if (in) {
                    char buf[8192]; unsigned long long left = e.size;
                    while (left) {
                        size_t n = fread(buf, 1, left < sizeof buf ? (size_t)left : sizeof buf, in);
                        if (!n) { fprintf(stderr, "pax: %s: file shrank\n", path); status = 1; memset(buf, 0, sizeof buf); n = left < sizeof buf ? (size_t)left : sizeof buf; }
                        emit(buf, n); left -= n;
                    }
                    if (strcmp(format, "cpio")) pad(512);
                }
            }
            if (in) fclose(in);
        }
    }
    if (S_ISDIR(s.st_mode) && !dflag) {
        struct dirent **list;
        int n = scandir(path, &list, NULL, alphasort);
        if (n < 0) { warn(path); return; }
        for (int i = 0; i < n; i++) {
            const char *d = list[i]->d_name;
            if (strcmp(d, ".") && strcmp(d, "..")) {
                char *child = xrealloc(NULL, strlen(path) + strlen(d) + 2);
                sprintf(child, "%s%s%s", path, path[strlen(path) - 1] == '/' ? "" : "/", d);
                add_file(child, 0);
                free(child);
            }
            free(list[i]);
        }
        free(list);
    }
}

/* ---- reading ---- */
static FILE *in;
static int get(void *p, size_t n) { return fread(p, 1, n, in) == n; }
static void skip(unsigned long long n) { char b[4096]; while (n) { size_t k = n < sizeof b ? (size_t)n : sizeof b; if (!get(b, k)) die(1, "unexpected end of archive"); n -= k; } }
static unsigned long long oct_field(const char *p, int n) { char b[32] = ""; memcpy(b, p, (size_t)n); return strtoull(b, NULL, 8); }
/* refuse names that would leave the current directory */
static int safe(const char *name) {
    if (*name == '/') return 0;
    for (const char *p = name; p; p = strchr(p, '/'), p = p ? p + 1 : NULL) if (p[0] == '.' && p[1] == '.' && (p[2] == '/' || !p[2])) return 0;
    return 1;
}
static void extract(Entry *e, unsigned long long padding) {
    char name[PATH_MAX];
    snprintf(name, sizeof name, "%s", e->name);
    size_t l = strlen(name);
    while (l > 1 && name[l - 1] == '/') name[--l] = 0;
    int want = selected(name) && substitute(name, sizeof name);
    if (want && !rflag) { e->name = name; listing(e); want = 0; }
    if (want && !safe(name)) { fprintf(stderr, "pax: %s: unsafe path, skipped\n", name); status = 1; want = 0; }
    if (want && newer_exists(name, e->mtime) && e->type != '5') want = 0;
    unsigned long long data = e->type == '0' ? e->size : 0;
    if (want) {
        if (vflag) fprintf(stderr, "%s\n", name);
        make_parents(name);
        /* never write through a symbolic link that the archive itself created */
        for (char *s = strchr(name, '/'); s; s = strchr(s + 1, '/')) {
            struct stat st; *s = 0;
            int bad = !lstat(name, &st) && S_ISLNK(st.st_mode);
            *s = '/';
            if (bad) { fprintf(stderr, "pax: %s: path crosses a symbolic link, skipped\n", name); status = 1; skip(data + padding); return; }
        }
        if (e->type == '5') { if (mkdir(name, 0777) && errno != EEXIST) warn(name); }
        else {
            unlink(name);
            if (e->type == '2') { if (symlink(e->link, name)) warn(name); }
            else if (e->type == '1') { if (!safe(e->link) || link(e->link, name)) warn(name); }
            else if (e->type == '6') { if (mkfifo(name, e->mode & 0777)) warn(name); }
            else if (e->type == '0') {
                int fd = open(name, O_WRONLY | O_CREAT | O_EXCL, 0666);
                FILE *o = fd >= 0 ? fdopen(fd, "w") : NULL;
                if (!o) warn(name);
                char b[8192];
                while (data) {
                    size_t k = data < sizeof b ? (size_t)data : sizeof b;
                    if (!get(b, k)) die(1, "unexpected end of archive");
                    if (o) fwrite(b, 1, k, o);
                    data -= k;
                }
                if (o && fclose(o)) warn(name);
            } else { fprintf(stderr, "pax: %s: device files are not created\n", name); status = 1; }
        }
        set_attributes(name, e);
    }
    skip(data + padding);
}
static void read_tar(const char *first) {
    char h[512];
    memcpy(h, first, 512);
    char *long_path = NULL, *long_link = NULL; unsigned long long long_size = 0; int have_size = 0;
    for (;;) {
        int zero = 1; for (int i = 0; i < 512; i++) if (h[i]) zero = 0;
        if (zero) return;
        unsigned sum = 0; for (int i = 0; i < 512; i++) sum += i >= 148 && i < 156 ? ' ' : (unsigned char)h[i];
        if (sum != oct_field(h + 148, 8)) die(1, "bad archive header");
        unsigned long long size = oct_field(h + 124, 12);
        char type = h[156] ? h[156] : '0';
        if (type == 'x' || type == 'g' || type == 'L' || type == 'K') {
            if (size > 1 << 20) die(1, "bad extended header");
            char *x = xrealloc(NULL, (size_t)size + 1);
            if (!get(x, (size_t)size)) die(1, "unexpected end of archive");
            x[size] = 0; skip((512 - size % 512) % 512);
            if (type == 'L') long_path = xstrdup(x);
            else if (type == 'K') long_link = xstrdup(x);
            else if (type == 'x') for (char *p = x; p < x + size;) {
                char *end; unsigned long len = strtoul(p, &end, 10);
                if (!len || p + len > x + size || *end != ' ') break;
                p[len - 1] = 0;
                if (!strncmp(end + 1, "path=", 5)) long_path = xstrdup(end + 6);
                else if (!strncmp(end + 1, "linkpath=", 9)) long_link = xstrdup(end + 10);
                else if (!strncmp(end + 1, "size=", 5)) long_size = strtoull(end + 6, NULL, 10), have_size = 1;
                p += len;
            }
            free(x);
        } else {
            char name[260], link_[101];
            if (h[345] && !memcmp(h + 257, "ustar", 5) && h[262] == 0) snprintf(name, sizeof name, "%.155s/%.100s", h + 345, h); else snprintf(name, sizeof name, "%.100s", h);
            snprintf(link_, sizeof link_, "%.100s", h + 157);
            Entry e = {0};
            e.name = long_path ? long_path : name; e.link = long_link ? long_link : link_;
            e.mode = (mode_t)oct_field(h + 100, 8); e.uid = (uid_t)oct_field(h + 108, 8); e.gid = (gid_t)oct_field(h + 116, 8);
            e.size = have_size ? long_size : size; e.mtime = (time_t)oct_field(h + 136, 12);
            e.type = type == '7' ? '0' : type;
            if (e.name[strlen(e.name) - 1] == '/' && e.type == '0') e.type = '5';
            snprintf(e.uname, sizeof e.uname, "%.32s", h + 265); snprintf(e.gname, sizeof e.gname, "%.32s", h + 297);
            extract(&e, e.type == '0' ? (512 - e.size % 512) % 512 : 0);
            long_path = long_link = NULL; have_size = 0;
        }
        if (!get(h, 512)) return;
    }
}
static void read_cpio(const char *first) {
    char h[76];
    memcpy(h, first, 76);
    for (;;) {
        if (memcmp(h, "070707", 6)) die(1, "bad cpio header");
        unsigned mode = (unsigned)oct_field(h + 18, 6);
        unsigned long long namesize = oct_field(h + 59, 6), size = oct_field(h + 65, 11);
        if (!namesize || namesize > PATH_MAX) die(1, "bad cpio header");
        char name[PATH_MAX + 1], target[PATH_MAX + 1] = "";
        if (!get(name, (size_t)namesize)) die(1, "unexpected end of archive");
        name[namesize] = 0;
        if (!strcmp(name, "TRAILER!!!")) return;
        Entry e = {0};
        e.name = name; e.mode = mode & 07777; e.uid = (uid_t)oct_field(h + 24, 6); e.gid = (gid_t)oct_field(h + 30, 6); e.mtime = (time_t)oct_field(h + 48, 11); e.size = size;
        e.type = (mode & 0170000) == 040000 ? '5' : (mode & 0170000) == 0120000 ? '2' : (mode & 0170000) == 010000 ? '6' : (mode & 0170000) == 020000 ? '3' : (mode & 0170000) == 060000 ? '4' : '0';
        if (e.type == '2') { if (size > PATH_MAX || !get(target, (size_t)size)) die(1, "bad link"); target[size] = 0; e.link = target; e.size = 0; size = 0; }
        extract(&e, e.type == '0' ? 0 : size);
        if (!get(h, 76)) return;
    }
}

int main(int argc, char **argv) {
    prog = "pax";
    int c;
    while ((c = getopt(argc, argv, "rwab:cdf:HikLno:p:s:tuvx:X")) != -1) {
        switch (c) {
        case 'r': rflag = 1; break; case 'w': wflag = 1; break; case 'v': vflag = 1; break; case 'k': kflag = 1; break; case 'u': uflag = 1; break;
        case 'n': nflag = 1; break; case 'd': dflag = 1; break; case 'c': cflag = 1; break; case 'L': follow_all = 1; break; case 'H': follow_args = 1; break;
        case 'f': archive = optarg; break; case 'x': format = optarg; break; case 's': if (nsubs < 32) subs[nsubs++] = optarg; break;
        case 'b': case 'p': case 't': case 'X': break;
        case 'a': die(1, "append (-a) is not supported"); case 'i': die(1, "interactive renaming (-i) is not supported"); case 'o': die(1, "-o options are not supported");
        default: return 1;
        }
    }
    if (strcmp(format, "ustar") && strcmp(format, "pax") && strcmp(format, "cpio")) die(1, "unknown format: %s", format);
    if (wflag && !rflag) {
        out = archive ? fopen(archive, "w") : stdout;
        if (!out) die(1, "%s: %s", archive, strerror(errno));
        struct stat s;
        if (!fstat(fileno(out), &s) && S_ISREG(s.st_mode)) out_dev = s.st_dev, out_ino = s.st_ino;
    }
    if (wflag) {
        if (rflag) { if (optind >= argc) die(1, "copy mode needs a destination directory"); destination = argv[--argc]; struct stat s; if (stat(destination, &s) || !S_ISDIR(s.st_mode)) die(1, "%s: not a directory", destination); }
        if (optind < argc) for (int i = optind; i < argc; i++) add_file(argv[i], 1);
        else { char *line = NULL; size_t cap = 0; ssize_t n; dflag = 1; while ((n = getline(&line, &cap, stdin)) > 0) { if (line[n - 1] == '\n') line[n - 1] = 0; add_file(line, 1); } free(line); }
        if (!rflag) {
            if (!strcmp(format, "cpio")) { Entry e = {0}; e.name = "TRAILER!!!"; e.type = '0'; write_header(&e); pad(512); }
            else { static const char zero[1024]; emit(zero, 1024); pad(10240); }
            if (fflush(out)) die(1, "write error");
        }
        return finish();
    }
    patterns = argv + optind; npat = argc - optind;
    used = calloc((size_t)npat + 1, sizeof *used);
    in = archive ? fopen(archive, "r") : stdin;
    if (!in) die(1, "%s: %s", archive, strerror(errno));
    char first[512];
    if (!get(first, 76)) die(1, "empty archive");
    if (!memcmp(first, "070707", 6)) read_cpio(first);
    else { if (!get(first + 76, 436)) die(1, "not an archive"); read_tar(first); }
    for (int i = 0; i < npat; i++) if (!used[i] && !cflag) { fprintf(stderr, "pax: %s: not found in archive\n", patterns[i]); status = 1; }
    return finish();
}
