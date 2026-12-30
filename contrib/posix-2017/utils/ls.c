#include "common.h"
#include <sys/ioctl.h>
#include <sys/sysmacros.h>
#include <wchar.h>
static int all, almost, longf, recurse, dirself, one, classify, slash, inode, blocks, reverse, bytime, bysize, nosort,
           numeric, noowner, nogroup, follow, cmdfollow, timekind, commas, across, quote, kib;
struct ent { char *name, *path; struct stat st; char *link; int ok; };
static int columns = 80, printed_any;

static struct timespec when(const struct stat *s) { return timekind == 'c' ? s->st_ctim : timekind == 'u' ? s->st_atim : s->st_mtim; }
static int cmp(const void *x, const void *y) {
    const struct ent *a = x, *b = y;
    int r = 0;
    if (bysize) r = (a->st.st_size < b->st.st_size) - (a->st.st_size > b->st.st_size);
    else if (bytime) {
        struct timespec p = when(&a->st), q = when(&b->st);
        r = (p.tv_sec < q.tv_sec) - (p.tv_sec > q.tv_sec);
        if (!r) r = (p.tv_nsec < q.tv_nsec) - (p.tv_nsec > q.tv_nsec);
    }
    if (!r) r = strcoll(a->name, b->name);
    return reverse ? -r : r;
}
static void modestring(mode_t m, char *s) {
    s[0] = S_ISDIR(m) ? 'd' : S_ISLNK(m) ? 'l' : S_ISCHR(m) ? 'c' : S_ISBLK(m) ? 'b' : S_ISFIFO(m) ? 'p' : S_ISSOCK(m) ? 's' : '-';
    for (int i = 0; i < 9; i++) s[1 + i] = m & (0400 >> i) ? "rwx"[i % 3] : '-';
    if (m & S_ISUID) s[3] = m & S_IXUSR ? 's' : 'S';
    if (m & S_ISGID) s[6] = m & S_IXGRP ? 's' : 'S';
    if (m & S_ISVTX) s[9] = m & S_IXOTH ? 't' : 'T';
    s[10] = 0;
}
static char suffix(const struct stat *s) {
    if (S_ISDIR(s->st_mode)) return classify || slash ? '/' : 0;
    if (!classify) return 0;
    return S_ISLNK(s->st_mode) ? '@' : S_ISFIFO(s->st_mode) ? '|' : S_ISSOCK(s->st_mode) ? '=' : s->st_mode & 0111 ? '*' : 0;
}
static long long blk(const struct stat *s) { return kib ? (s->st_blocks + 1) / 2 : s->st_blocks; }
static void shown(const char *n) { for (; *n; n++) putchar(quote && iscntrl((unsigned char)*n) ? '?' : *n); }
static int namewidth(const char *n) {
    wchar_t w[1024];
    size_t k = mbstowcs(w, n, 1024);
    if (k == (size_t)-1) return (int)strlen(n);
    int r = wcswidth(w, k);
    return r < 0 ? (int)strlen(n) : r;
}
static void owner(const struct stat *s, char *u, char *g) {
    struct passwd *p = numeric ? NULL : getpwuid(s->st_uid);
    struct group *q = numeric ? NULL : getgrgid(s->st_gid);
    if (p) snprintf(u, 64, "%s", p->pw_name); else snprintf(u, 64, "%u", (unsigned)s->st_uid);
    if (q) snprintf(g, 64, "%s", q->gr_name); else snprintf(g, 64, "%u", (unsigned)s->st_gid);
}
static void listing(struct ent *e, size_t n, int total) {
    if (!nosort && n) qsort(e, n, sizeof *e, cmp);
    long long sum = 0;
    int wi = 1, wb = 1, wl = 1, wu = 1, wg = 1, ws = 1;
    char u[64], g[64], tmp[64];
#define W(var, ...) do { int l = snprintf(tmp, sizeof tmp, __VA_ARGS__); if (l > var) var = l; } while (0)
    for (size_t i = 0; i < n; i++) {
        struct stat *s = &e[i].st;
        sum += blk(s);
        W(wi, "%llu", (unsigned long long)s->st_ino); W(wb, "%lld", blk(s));
        if (longf) {
            owner(s, u, g);
            W(wl, "%lu", (unsigned long)s->st_nlink); W(wu, "%s", u); W(wg, "%s", g);
            if (S_ISCHR(s->st_mode) || S_ISBLK(s->st_mode)) W(ws, "%u, %u", major(s->st_rdev), minor(s->st_rdev));
            else W(ws, "%lld", (long long)s->st_size);
        }
    }
    if (total && (longf || blocks)) printf("total %lld\n", sum);
    if (longf) {
        time_t now = time(NULL);
        for (size_t i = 0; i < n; i++) {
            struct stat *s = &e[i].st;
            char m[11], date[64], size[32];
            modestring(s->st_mode, m);
            owner(s, u, g);
            time_t t = when(s).tv_sec;
            struct tm *tm = localtime(&t);
            strftime(date, sizeof date, t > now || now - t > 15778476 ? "%b %e  %Y" : "%b %e %H:%M", tm);
            if (S_ISCHR(s->st_mode) || S_ISBLK(s->st_mode)) snprintf(size, sizeof size, "%u, %u", major(s->st_rdev), minor(s->st_rdev));
            else snprintf(size, sizeof size, "%lld", (long long)s->st_size);
            if (inode) printf("%*llu ", wi, (unsigned long long)s->st_ino);
            if (blocks) printf("%*lld ", wb, blk(s));
            printf("%s %*lu ", m, wl, (unsigned long)s->st_nlink);
            if (!noowner) printf("%-*s ", wu, u);
            if (!nogroup) printf("%-*s ", wg, g);
            printf("%*s %s ", ws, size, date);
            shown(e[i].name);
            if (e[i].link) { printf(" -> "); shown(e[i].link); }
            else if (suffix(s)) putchar(suffix(s));
            putchar('\n');
        }
        return;
    }
    int cell = 0, *wd = xrealloc(NULL, (n + 1) * sizeof *wd);
    for (size_t i = 0; i < n; i++) {
        wd[i] = namewidth(e[i].name) + (suffix(&e[i].st) != 0) + (inode ? wi + 1 : 0) + (blocks ? wb + 1 : 0);
        if (wd[i] > cell) cell = wd[i];
    }
    cell += 2;
    size_t cols = one || commas ? 1 : (size_t)(columns / (cell ? cell : 1));
    if (!cols) cols = 1;
    size_t rows = cols ? (n + cols - 1) / cols : n;
    int x = 0;
    for (size_t k = 0; k < (commas || one ? n : rows * cols); k++) {
        size_t i = commas || one || across ? k : (k % cols) * rows + k / cols;
        int endrow = !commas && (one || (k + 1) % cols == 0);
        if (i < n) {
            if (commas && k) {
                if (x + 2 + wd[i] >= columns) { printf(",\n"); x = 0; }
                else { printf(", "); x += 2; }
            }
            if (inode) printf("%*llu ", wi, (unsigned long long)e[i].st.st_ino);
            if (blocks) printf("%*lld ", wb, blk(&e[i].st));
            shown(e[i].name);
            if (suffix(&e[i].st)) putchar(suffix(&e[i].st));
            x += wd[i];
            int lastcol = across ? i + 1 >= n : i + rows >= n;
            if (!endrow && !commas && !lastcol) printf("%*s", cell - wd[i], "");
        }
        if (endrow) putchar('\n');
    }
    if (commas && n) putchar('\n');
    free(wd);
}
static int load(struct ent *e, const char *path, int followlink) {
    if ((followlink ? stat : lstat)(path, &e->st) && !(followlink && !lstat(path, &e->st))) { warn(path); return -1; }
    e->link = NULL;
    if (S_ISLNK(e->st.st_mode) && longf) {
        char b[PATH_MAX];
        ssize_t l = readlink(path, b, sizeof b - 1);
        if (l >= 0) b[l] = 0, e->link = xstrdup(b);
    }
    return 0;
}
struct seen { dev_t d; ino_t i; const struct seen *up; };
static void directory(const char *path, int header, const struct seen *up) {
    struct stat me;
    if (stat(path, &me)) { warn(path); return; }
    for (const struct seen *s = up; s; s = s->up)
        if (s->d == me.st_dev && s->i == me.st_ino) { fprintf(stderr, "ls: %s: loop\n", path); status = 1; return; }
    DIR *d = opendir(path);
    if (!d) { warn(path); return; }
    struct ent *e = NULL; size_t n = 0, cap = 0;
    for (struct dirent *de; (de = readdir(d));) {
        if (de->d_name[0] == '.' && !all && !(almost && strcmp(de->d_name, ".") && strcmp(de->d_name, ".."))) continue;
        if (n == cap) e = xrealloc(e, (cap = cap * 2 + 64) * sizeof *e);
        char *full = xrealloc(NULL, strlen(path) + strlen(de->d_name) + 2);
        sprintf(full, "%s%s%s", path, path[strlen(path) - 1] == '/' ? "" : "/", de->d_name);
        if (load(&e[n], full, follow)) { free(full); continue; }
        e[n].name = xstrdup(de->d_name); e[n].path = full; n++;
    }
    closedir(d);
    if (printed_any) putchar('\n');
    if (header) printf("%s:\n", path);
    printed_any = 1;
    listing(e, n, 1);
    struct seen here = {me.st_dev, me.st_ino, up};
    for (size_t i = 0; i < n; i++) {
        if (recurse && S_ISDIR(e[i].st.st_mode) && strcmp(e[i].name, ".") && strcmp(e[i].name, "..")) directory(e[i].path, 1, &here);
        free(e[i].name); free(e[i].path); free(e[i].link);
    }
    free(e);
}
int main(int argc, char **argv) {
    prog = "ls";
    setlocale(LC_ALL, "");
    int tty = isatty(1), c, explicit_format = 0;
    one = !tty; quote = tty;
    while ((c = getopt(argc, argv, "ikqrsglnoACFHLR1acdfmptux")) != -1) {
        switch (c) {
        case 'i': inode = 1; break; case 'k': kib = 1; break; case 'q': quote = 1; break; case 'r': reverse = 1; break;
        case 's': blocks = 1; break; case 'l': longf = 1; break; case 'n': longf = numeric = 1; break;
        case 'g': longf = noowner = 1; break; case 'o': longf = nogroup = 1; break;
        case 'A': almost = 1; break; case 'a': all = 1; break; case 'd': dirself = 1; break; case 'F': classify = 1; break;
        case 'p': slash = 1; break; case 'H': cmdfollow = 1; break; case 'L': follow = 1; break; case 'R': recurse = 1; break;
        case '1': one = 1, commas = across = 0; break;
        case 'C': one = longf = commas = across = 0; explicit_format = 1; break;
        case 'x': across = 1, one = longf = commas = 0; break;
        case 'm': commas = 1, one = longf = 0; break;
        case 'c': timekind = 'c'; break; case 'u': timekind = 'u'; break;
        case 't': bytime = 1, bysize = 0; break; case 'S': bysize = 1; break;
        case 'f': nosort = all = 1; break;
        default: return 2;
        }
    }
    (void)explicit_format;
    if ((timekind) && !longf && !bytime) bytime = 1;
    const char *cl = getenv("COLUMNS");
    struct winsize ws;
    if (cl && atoi(cl) > 0) columns = atoi(cl);
    else if (tty && !ioctl(1, TIOCGWINSZ, &ws) && ws.ws_col) columns = ws.ws_col;
    NEXT(argv, argc);
    static char *dot[] = {"."};
    if (!argc) argv = dot, argc = 1;
    struct ent *files = xrealloc(NULL, (size_t)argc * sizeof *files), *dirs = xrealloc(NULL, (size_t)argc * sizeof *dirs);
    size_t nf = 0, nd = 0;
    for (int i = 0; i < argc; i++) {
        struct ent e;
        int fol = follow || cmdfollow || (!longf && !dirself && !classify);
        if (load(&e, argv[i], fol)) { status = 2; continue; }
        e.name = e.path = argv[i];
        if (S_ISDIR(e.st.st_mode) && !dirself) dirs[nd++] = e; else files[nf++] = e;
    }
    if (nf) { listing(files, nf, 0); printed_any = 1; }
    if (!nosort && nd) qsort(dirs, nd, sizeof *dirs, cmp);
    for (size_t i = 0; i < nd; i++) directory(dirs[i].path, argc > 1 || recurse, NULL);
    return finish();
}
