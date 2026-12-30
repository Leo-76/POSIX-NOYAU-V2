/* SCCS: admin, get, delta, unget, sact, prs, rmdel, val and the sccs front end, in one program
 * selected by its name. History is kept in the standard interleaved ("weave") s-file format.
 * Not supported: include/exclude lists and reports (get -i/-x/-l), delta -p and -g, MR validation
 * programs. */
#include "common.h"
#include <libgen.h>
#define SOH '\001'
typedef struct {
    char type, sid[32], date[9], time[9], user[32];
    int serial, pred, ins, del, unch;
    char **extra; int nextra;                  /* comment, MR and list lines, as stored */
} Delta;
typedef struct {
    Delta *d; int n;                           /* newest first, as in the file */
    char **users; int nusers;
    char **flags; int nflags;
    char **desc; int ndesc;
    char **body; int nbody;
} Sfile;
static const char *me;                         /* name of the utility being run */

static void push(char ***v, int *n, const char *s) { *v = xrealloc(*v, (size_t)(*n + 1) * sizeof **v); (*v)[(*n)++] = xstrdup(s); }
static const char *user_name(void) { struct passwd *p = getpwuid(getuid()); return p ? p->pw_name : "unknown"; }
/* s.name -> name; returns NULL if the path is not an SCCS file */
static const char *g_name(const char *path) {
    const char *b = strrchr(path, '/');
    b = b ? b + 1 : path;
    return b[0] == 's' && b[1] == '.' && b[2] ? b + 2 : NULL;
}
static char *sibling(const char *path, char letter) {      /* dir/s.name -> dir/p.name */
    char *r = xstrdup(path), *b = strrchr(r, '/');
    b = b ? b + 1 : r;
    *b = letter;
    return r;
}
static unsigned checksum(const char *data, size_t n) {
    unsigned sum = 0;
    for (size_t i = 0; i < n; i++) sum += (unsigned)(int)(signed char)data[i];
    return sum & 0xffff;
}
static int load(const char *path, Sfile *s) {
    memset(s, 0, sizeof *s);
    FILE *f = fopen(path, "r");
    if (!f) { warn(path); return -1; }
    char *line = NULL; size_t cap = 0; ssize_t len;
    char *all = NULL; size_t total = 0;
    int state = 0, first = 1;
    unsigned stored = 0;
    while ((len = getline(&line, &cap, f)) >= 0) {
        all = xrealloc(all, total + (size_t)len + 1);
        if (!first) { memcpy(all + total, line, (size_t)len); total += (size_t)len; }
        if (len && line[len - 1] == '\n') line[len - 1] = 0;
        if (first) {
            if (line[0] != SOH || line[1] != 'h') goto bad;
            stored = (unsigned)atoi(line + 2);
            first = 0;
            continue;
        }
        if (state == 4) { push(&s->body, &s->nbody, line); continue; }
        if (line[0] != SOH) {
            if (state == 2) push(&s->users, &s->nusers, line);
            else if (state == 3) push(&s->desc, &s->ndesc, line);
            else goto bad;
            continue;
        }
        switch (line[1]) {
        case 's': {
            s->d = xrealloc(s->d, (size_t)(s->n + 1) * sizeof *s->d);
            Delta *d = &s->d[s->n++];
            memset(d, 0, sizeof *d);
            if (sscanf(line + 2, " %d/%d/%d", &d->ins, &d->del, &d->unch) != 3) goto bad;
            break;
        }
        case 'd': {
            if (!s->n) goto bad;
            Delta *d = &s->d[s->n - 1];
            if (sscanf(line + 2, " %c %31s %8s %8s %31s %d %d", &d->type, d->sid, d->date, d->time, d->user, &d->serial, &d->pred) != 7) goto bad;
            break;
        }
        case 'i': case 'x': case 'g': case 'm': case 'c':
            if (!s->n) goto bad;
            push(&s->d[s->n - 1].extra, &s->d[s->n - 1].nextra, line);
            break;
        case 'e': break;
        case 'u': state = 2; break;
        case 'U': state = 0; break;
        case 'f': push(&s->flags, &s->nflags, line + 3); break;
        case 't': state = 3; break;
        case 'T': state = 4; break;
        default: goto bad;
        }
    }
    if (state != 4) goto bad;
    if (checksum(all ? all : "", total) != stored) { fprintf(stderr, "%s: %s: corrupted file (checksum)\n", me, path); status = 1; fclose(f); return -1; }
    free(all); free(line);
    fclose(f);
    return 0;
bad:
    fprintf(stderr, "%s: %s: not an SCCS file\n", me, path);
    status = 1;
    fclose(f);
    return -1;
}
static int save(const char *path, const Sfile *s) {
    char *buf = NULL; size_t len = 0;
    FILE *m = open_memstream(&buf, &len);
    for (int i = 0; i < s->n; i++) {
        const Delta *d = &s->d[i];
        fprintf(m, "%cs %05d/%05d/%05d\n%cd %c %s %s %s %s %d %d\n", SOH, d->ins, d->del, d->unch, SOH, d->type, d->sid, d->date, d->time, d->user, d->serial, d->pred);
        for (int k = 0; k < d->nextra; k++) fprintf(m, "%s\n", d->extra[k]);
        fprintf(m, "%ce\n", SOH);
    }
    fprintf(m, "%cu\n", SOH);
    for (int i = 0; i < s->nusers; i++) fprintf(m, "%s\n", s->users[i]);
    fprintf(m, "%cU\n", SOH);
    for (int i = 0; i < s->nflags; i++) fprintf(m, "%cf %s\n", SOH, s->flags[i]);
    fprintf(m, "%ct\n", SOH);
    for (int i = 0; i < s->ndesc; i++) fprintf(m, "%s\n", s->desc[i]);
    fprintf(m, "%cT\n", SOH);
    for (int i = 0; i < s->nbody; i++) fprintf(m, "%s\n", s->body[i]);
    fclose(m);
    char *tmp = sibling(path, 'x');
    FILE *f = fopen(tmp, "w");
    if (!f) { warn(tmp); return -1; }
    fprintf(f, "%ch%05u\n", SOH, checksum(buf, len));
    fwrite(buf, 1, len, f);
    int bad = ferror(f) | fclose(f);
    chmod(tmp, 0444);
    if (bad || rename(tmp, path)) { warn(path); unlink(tmp); return -1; }
    free(buf);
    return 0;
}
/* the z. file keeps two writers apart */
static char *lock_file(const char *path) {
    char *z = sibling(path, 'z');
    int fd = open(z, O_WRONLY | O_CREAT | O_EXCL, 0444);
    if (fd < 0) { fprintf(stderr, "%s: %s: locked by another process (%s)\n", me, path, z); status = 1; return NULL; }
    close(fd);
    return z;
}
static const char *flag(const Sfile *s, char name) {
    for (int i = 0; i < s->nflags; i++) if (s->flags[i][0] == name) return s->flags[i][1] ? s->flags[i] + 2 : "";
    return NULL;
}
static int parts(const char *sid, int *v) { memset(v, 0, 4 * sizeof *v); return sscanf(sid, "%d.%d.%d.%d", &v[0], &v[1], &v[2], &v[3]); }
static const Delta *by_serial(const Sfile *s, int serial) { for (int i = 0; i < s->n; i++) if (s->d[i].serial == serial) return &s->d[i]; return NULL; }
static int sid_newer(const Delta *a, const Delta *b) {
    int x[4], y[4];
    parts(a->sid, x); parts(b->sid, y);
    for (int i = 0; i < 4; i++) if (x[i] != y[i]) return x[i] > y[i];
    return 0;
}
/* the delta that a (possibly partial) SID, or a cut-off date, selects */
static const Delta *select_delta(const Sfile *s, const char *sid, const char *cutoff) {
    int want[4], nwant = 0;
    if (sid) nwant = parts(sid, want);
    else if (flag(s, 'd')) nwant = parts(flag(s, 'd'), want);
    const Delta *best = NULL;
    for (int i = 0; i < s->n; i++) {
        const Delta *d = &s->d[i];
        if (d->type != 'D') continue;
        if (cutoff) { char when[16]; snprintf(when, sizeof when, "%.2s%.2s%.2s%.2s%.2s%.2s", d->date, d->date + 3, d->date + 6, d->time, d->time + 3, d->time + 6); if (strncmp(when, cutoff, strlen(cutoff)) > 0) continue; }
        int v[4], n = parts(d->sid, v);
        if (nwant == 0) { if (n != 2) continue; }
        else if (nwant == 1) { if (n != 2 || v[0] > want[0]) continue; }
        else if (nwant == 2) { if (n != 2 || v[0] != want[0] || v[1] != want[1]) continue; }
        else if (nwant == 3) { if (n != 4 || v[0] != want[0] || v[1] != want[1] || v[2] != want[2]) continue; }
        else if (strcmp(d->sid, sid)) continue;
        if (!best || sid_newer(d, best)) best = d;
    }
    return best;
}
/* serials making up a version: the delta and its predecessors */
static char *applied_set(const Sfile *s, const Delta *d) {
    int max = 0;
    for (int i = 0; i < s->n; i++) if (s->d[i].serial > max) max = s->d[i].serial;
    char *set = calloc((size_t)max + 2, 1);
    for (int guard = 0; d && guard <= s->n; guard++, d = by_serial(s, d->pred)) set[d->serial] = 1;
    return set;
}
typedef struct { int body, serial; } Line;                  /* index into the body, delta that added it */
static int extract(const Sfile *s, const char *applied, Line **out) {
    int *open_ = xrealloc(NULL, (size_t)(s->nbody + 1) * sizeof *open_), nopen = 0;   /* +n insert, -n delete */
    Line *v = xrealloc(NULL, (size_t)(s->nbody + 1) * sizeof *v);
    int max = 0, n = 0;
    for (int i = 0; i < s->n; i++) if (s->d[i].serial > max) max = s->d[i].serial;
    for (int i = 0; i < s->nbody; i++) {
        const char *l = s->body[i];
        if (l[0] == SOH) {
            int serial = atoi(l + 3);
            if (l[1] == 'I') open_[nopen++] = serial;
            else if (l[1] == 'D') open_[nopen++] = -serial;
            else if (l[1] == 'E') for (int k = nopen - 1; k >= 0; k--) if (abs(open_[k]) == serial) { memmove(open_ + k, open_ + k + 1, (size_t)(nopen - k - 1) * sizeof *open_); nopen--; break; }
            continue;
        }
        int inserted = 0, deleted = 0;
        for (int k = 0; k < nopen; k++) {
            int serial = abs(open_[k]);
            if (serial > max) continue;
            if (open_[k] > 0) { if (serial > inserted) inserted = serial; }
            else if (applied[serial]) deleted = 1;
        }
        if (inserted && applied[inserted] && !deleted) v[n++] = (Line){i, inserted};
    }
    free(open_);
    *out = v;
    return n;
}
/* %X% identification keywords */
static void expand(FILE *out, const char *line, const Sfile *s, const Delta *d, const char *path, int lineno) {
    int v[4];
    parts(d->sid, v);
    time_t now = time(NULL);
    struct tm tm = *localtime(&now);
    const char *module = flag(s, 'm') ? flag(s, 'm') : g_name(path);
    for (const char *p = line; *p;) {
        if (p[0] != '%' || !p[1] || p[2] != '%' || !strchr("MIRLBSDHTEGUFPQCZWYA", p[1])) { putc(*p++, out); continue; }
        char k = p[1];
        const char *type = flag(s, 't') ? flag(s, 't') : "", *q = flag(s, 'q') ? flag(s, 'q') : "";
        switch (k) {
        case 'M': fputs(module, out); break;
        case 'I': fputs(d->sid, out); break;
        case 'R': fprintf(out, "%d", v[0]); break;
        case 'L': fprintf(out, "%d", v[1]); break;
        case 'B': fprintf(out, "%d", v[2]); break;
        case 'S': fprintf(out, "%d", v[3]); break;
        case 'D': fprintf(out, "%02d/%02d/%02d", tm.tm_year % 100, tm.tm_mon + 1, tm.tm_mday); break;
        case 'H': fprintf(out, "%02d/%02d/%02d", tm.tm_mon + 1, tm.tm_mday, tm.tm_year % 100); break;
        case 'T': fprintf(out, "%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec); break;
        case 'E': fputs(d->date, out); break;
        case 'G': fprintf(out, "%.2s/%.2s/%.2s", d->date + 3, d->date + 6, d->date); break;
        case 'U': fputs(d->time, out); break;
        case 'Y': fputs(type, out); break;
        case 'F': { const char *b = strrchr(path, '/'); fputs(b ? b + 1 : path, out); break; }
        case 'P': { char full[PATH_MAX]; fputs(realpath(path, full) ? full : path, out); break; }
        case 'Q': fputs(q, out); break;
        case 'C': fprintf(out, "%d", lineno); break;
        case 'Z': fputs("@(#)", out); break;
        case 'W': fprintf(out, "@(#)%s\t%s", module, d->sid); break;
        case 'A': fprintf(out, "@(#)%s %s %s@(#)", type, module, d->sid); break;
        }
        p += 3;
    }
    putc('\n', out);
}
static void next_sid(const Sfile *s, const Delta *d, int release, int branch, char *out) {
    int v[4], n = parts(d->sid, v);
    const Delta *top = select_delta(s, "9999", NULL);
    int leaf = 1;
    for (int i = 0; i < s->n; i++) if (s->d[i].type == 'D' && s->d[i].pred == d->serial) leaf = 0;
    if (!branch && leaf) {
        if (n == 4) snprintf(out, 32, "%d.%d.%d.%d", v[0], v[1], v[2], v[3] + 1);
        else if (release > v[0] && top == d) snprintf(out, 32, "%d.1", release);
        else snprintf(out, 32, "%d.%d", v[0], v[1] + 1);
        return;
    }
    int highest = 0;
    for (int i = 0; i < s->n; i++) {
        int w[4];
        if (parts(s->d[i].sid, w) == 4 && w[0] == v[0] && w[1] == v[1] && w[2] > highest) highest = w[2];
    }
    snprintf(out, 32, "%d.%d.%d.1", v[0], v[1], highest + 1);
}
static void now_stamp(char *date, char *clock_) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(date, 9, "%y/%m/%d", t);
    strftime(clock_, 9, "%H:%M:%S", t);
}
typedef struct { char old[32], new_[32], user[32], date[9], time[9]; } Pending;
static int read_pending(const char *path, Pending **out) {
    char *p = sibling(path, 'p');
    FILE *f = fopen(p, "r");
    free(p);
    Pending *v = NULL, e;
    int n = 0;
    char line[512];
    while (f && fgets(line, sizeof line, f))
        if (sscanf(line, "%31s %31s %31s %8s %8s", e.old, e.new_, e.user, e.date, e.time) == 5) { v = xrealloc(v, (size_t)(n + 1) * sizeof *v); v[n++] = e; }
    if (f) fclose(f);
    *out = v;
    return n;
}
static void write_pending(const char *path, const Pending *v, int n) {
    char *p = sibling(path, 'p');
    unlink(p);
    if (n) {
        FILE *f = fopen(p, "w");
        if (!f) warn(p);
        else {
            for (int i = 0; i < n; i++) fprintf(f, "%s %s %s %s %s\n", v[i].old, v[i].new_, v[i].user, v[i].date, v[i].time);
            fclose(f);
        }
    }
    free(p);
}
/* choose the pending edit of this user that -r (old or new SID) designates */
static int pick_pending(const char *path, const Pending *v, int n, const char *sid) {
    int found = -1, count = 0;
    for (int i = 0; i < n; i++)
        if (!strcmp(v[i].user, user_name()) && (!sid || !strcmp(v[i].old, sid) || !strcmp(v[i].new_, sid))) found = i, count++;
    if (count != 1) { fprintf(stderr, "%s: %s: %s\n", me, path, count ? "several edits are pending: use -r" : "no edit is pending for you"); status = 1; return -1; }
    return found;
}

/* ---- get ---- */
static void get(const char *path, const char *sid, const char *cutoff, int edit, int to_stdout, int silent, int keep, int no_text, int branch, int show_serial_sid, int show_module) {
    Sfile s;
    if (load(path, &s)) return;
    const Delta *d = select_delta(&s, sid, cutoff);
    if (!d) { fprintf(stderr, "%s: %s: no such version\n", me, path); status = 1; return; }
    FILE *info = to_stdout ? stderr : stdout;
    char newsid[32] = "";
    if (edit) {
        if (s.nusers) {
            int ok = 0;
            struct passwd *p = getpwuid(getuid());
            for (int i = 0; i < s.nusers; i++) ok |= !strcmp(s.users[i], user_name()) || (p && isdigit((unsigned char)s.users[i][0]) && atoi(s.users[i]) == (int)p->pw_gid);
            if (!ok) { fprintf(stderr, "%s: %s: you are not authorised to make deltas\n", me, path); status = 1; return; }
        }
        Pending *v;
        int n = read_pending(path, &v);
        next_sid(&s, d, sid ? atoi(sid) : 0, branch && flag(&s, 'b'), newsid);
        for (int i = 0; i < n; i++)
            if (!flag(&s, 'j') && !strcmp(v[i].old, d->sid)) { fprintf(stderr, "%s: %s: %s is already being edited by %s\n", me, path, d->sid, v[i].user); status = 1; return; }
        const char *g = g_name(path);
        struct stat st;
        if (!to_stdout && !stat(g, &st) && (st.st_mode & 0222)) { fprintf(stderr, "%s: %s: writable %s exists\n", me, path, g); status = 1; return; }
        v = xrealloc(v, (size_t)(n + 1) * sizeof *v);
        Pending *e = &v[n];
        snprintf(e->old, 32, "%s", d->sid); snprintf(e->new_, 32, "%s", newsid); snprintf(e->user, 32, "%s", user_name());
        now_stamp(e->date, e->time);
        write_pending(path, v, n + 1);
    }
    if (!silent) fprintf(info, "%s\n", d->sid);
    if (edit && !silent) fprintf(info, "new delta %s\n", newsid);
    if (no_text) return;
    char *set = applied_set(&s, d);
    Line *lines;
    int n = extract(&s, set, &lines);
    FILE *out = stdout;
    const char *g = g_name(path);
    if (!to_stdout) {
        unlink(g);
        int fd = open(g, O_WRONLY | O_CREAT | O_EXCL, edit || keep ? 0666 : 0444);
        out = fd < 0 ? NULL : fdopen(fd, "w");
        if (!out) { warn(g); return; }
    }
    for (int i = 0; i < n; i++) {
        if (show_module) fprintf(out, "%s\t", flag(&s, 'm') ? flag(&s, 'm') : g);
        if (show_serial_sid) fprintf(out, "%s\t", by_serial(&s, lines[i].serial)->sid);
        const char *text = s.body[lines[i].body];
        if (edit || keep) fprintf(out, "%s\n", text);
        else expand(out, text, &s, d, path, i + 1);
    }
    if (out != stdout && fclose(out)) warn(g);
    if (!silent) fprintf(info, "%d lines\n", n);
}

/* ---- delta ---- */
static void add_comment(Delta *d, const char *mrs, const char *comment) {
    if (mrs) { char *copy = xstrdup(mrs); for (char *t = strtok(copy, " \t\n"); t; t = strtok(NULL, " \t\n")) { char l[256]; snprintf(l, sizeof l, "%cm %s", SOH, t); push(&d->extra, &d->nextra, l); } free(copy); }
    for (const char *p = comment; p && *p;) {
        size_t n = strcspn(p, "\n");
        char *l = xrealloc(NULL, n + 4);
        snprintf(l, n + 4, "%cc %.*s", SOH, (int)n, p);
        push(&d->extra, &d->nextra, l);
        free(l);
        p += n + (p[n] == '\n');
    }
}
static int read_lines(const char *path, char ***out) {
    FILE *f = strcmp(path, "-") ? fopen(path, "r") : stdin;
    if (!f) { warn(path); return -1; }
    char **v = NULL, *line = NULL; int n = 0; size_t cap = 0; ssize_t len;
    while ((len = getline(&line, &cap, f)) >= 0) {
        if (len && line[len - 1] == '\n') line[--len] = 0;
        if (line[0] == SOH || (ssize_t)strlen(line) != len) { fprintf(stderr, "%s: %s: not a text file\n", me, path); status = 1; return -1; }
        push(&v, &n, line);
    }
    free(line);
    if (f != stdin) fclose(f);
    *out = v;
    return n;
}
static void delta(const char *path, const char *sid, const char *mrs, const char *comment, int silent, int keep) {
    Sfile s;
    Pending *p;
    int np = read_pending(path, &p), k = pick_pending(path, p, np, sid);
    if (k < 0 || load(path, &s)) return;
    const Delta *old = NULL;
    for (int i = 0; i < s.n; i++) if (s.d[i].type == 'D' && !strcmp(s.d[i].sid, p[k].old)) old = &s.d[i];
    const char *g = g_name(path);
    char **now;
    if (!old) { fprintf(stderr, "%s: %s: version %s no longer exists\n", me, path, p[k].old); status = 1; return; }
    int nn = read_lines(g, &now);
    if (nn < 0) return;
    char *lock = lock_file(path);
    if (!lock) return;
    char *set = applied_set(&s, old);
    Line *lines;
    int no = extract(&s, set, &lines);
    /* longest common subsequence after trimming the common ends */
    int head = 0, tail = 0;
    while (head < no && head < nn && !strcmp(s.body[lines[head].body], now[head])) head++;
    while (tail < no - head && tail < nn - head && !strcmp(s.body[lines[no - 1 - tail].body], now[nn - 1 - tail])) tail++;
    int a = no - head - tail, b = nn - head - tail;
    if ((size_t)(a + 1) * (size_t)(b + 1) > 100000000u) { fprintf(stderr, "%s: %s: change too large\n", me, path); status = 1; unlink(lock); return; }
    int *t = xrealloc(NULL, (size_t)(a + 1) * (size_t)(b + 1) * sizeof *t);
#define T(i, j) t[(size_t)(i) * (size_t)(b + 1) + (size_t)(j)]
    for (int i = a; i >= 0; i--)
        for (int j = b; j >= 0; j--)
            T(i, j) = i == a || j == b ? 0 : !strcmp(s.body[lines[head + i].body], now[head + j]) ? T(i + 1, j + 1) + 1 : T(i + 1, j) > T(i, j + 1) ? T(i + 1, j) : T(i, j + 1);
    char *removed = calloc((size_t)no + 1, 1);
    int *added_after = xrealloc(NULL, (size_t)(nn + 1) * sizeof *added_after);    /* old line preceding each new line */
    for (int i = 0; i < nn; i++) added_after[i] = -2;
    int i = 0, j = 0, ins = 0, del = 0;
    while (i < a || j < b) {
        if (i < a && j < b && !strcmp(s.body[lines[head + i].body], now[head + j])) i++, j++;
        else if (j == b || (i < a && T(i + 1, j) >= T(i, j + 1))) removed[head + i] = 1, del++, i++;
        else added_after[head + j] = head + i - 1, ins++, j++;
    }
    int serial = 0;
    for (int x = 0; x < s.n; x++) if (s.d[x].serial > serial) serial = s.d[x].serial;
    serial++;
    /* rebuild the weave */
    char **body = NULL; int nbody = 0, next_old = 0, next_new = 0;
    char ctl[32];
#define CTL(c) do { snprintf(ctl, sizeof ctl, "%c" c " %d", SOH, serial); push(&body, &nbody, ctl); } while (0)
    for (int pos = -1; pos < s.nbody; pos++) {
        if (pos >= 0) {
            int is_old = next_old < no && lines[next_old].body == pos;
            if (is_old && removed[next_old]) {
                CTL("D");
                push(&body, &nbody, s.body[pos]);
                /* extend over directly following removed lines */
                while (next_old + 1 < no && removed[next_old + 1] && lines[next_old + 1].body == pos + 1) {
                    int pending_ins = 0;
                    for (int q = next_new; q < nn; q++) if (added_after[q] == next_old) pending_ins = 1;
                    if (pending_ins) break;
                    pos++; next_old++;
                    push(&body, &nbody, s.body[pos]);
                }
                CTL("E");
            } else push(&body, &nbody, s.body[pos]);
            if (!is_old) continue;
            next_old++;
        }
        /* new lines that follow old line number next_old - 1 */
        int any = 0;
        for (; next_new < nn; next_new++) {
            if (added_after[next_new] == -2) continue;
            if (added_after[next_new] != next_old - 1) break;
            if (!any) { CTL("I"); any = 1; }
            push(&body, &nbody, now[next_new]);
        }
        if (any) CTL("E");
    }
    s.body = body; s.nbody = nbody;
    s.d = xrealloc(s.d, (size_t)(s.n + 1) * sizeof *s.d);
    int old_serial = 0;
    for (int x = 0; x < s.n; x++) if (!strcmp(s.d[x].sid, p[k].old) && s.d[x].type == 'D') old_serial = s.d[x].serial;
    memmove(s.d + 1, s.d, (size_t)s.n * sizeof *s.d);
    s.n++;
    Delta *d = &s.d[0];
    memset(d, 0, sizeof *d);
    d->type = 'D'; d->serial = serial; d->pred = old_serial; d->ins = ins; d->del = del; d->unch = no - del;
    snprintf(d->sid, 32, "%s", p[k].new_);
    now_stamp(d->date, d->time);
    snprintf(d->user, 32, "%s", user_name());
    add_comment(d, mrs, comment);
    if (!save(path, &s)) {
        if (!silent) printf("%s\n%d inserted\n%d deleted\n%d unchanged\n", d->sid, ins, del, no - del);
        memmove(p + k, p + k + 1, (size_t)(np - k - 1) * sizeof *p);
        write_pending(path, p, np - 1);
        if (!keep) unlink(g);
    }
    unlink(lock);
}

/* ---- admin ---- */
typedef struct { char *v[32]; int n; } List;
static void admin(const char *path, int create, const char *initial, const char *release, const char *mrs, const char *comment, const char *desc_file, int set_desc,
                  List *setf, List *delf, List *addu, List *delu, int check, int fix_sum) {
    if (!g_name(path)) { fprintf(stderr, "admin: %s: the name must begin with s.\n", path); status = 1; return; }
    Sfile s;
    if (check) { load(path, &s); return; }
    if (fix_sum) {
        FILE *f = fopen(path, "r");
        if (!f) { warn(path); return; }
        char *all = NULL; size_t n = 0, cap = 0, r;
        do { if (n + 4096 > cap) all = xrealloc(all, cap = cap * 2 + 8192); r = fread(all + n, 1, 4096, f); n += r; } while (r);
        fclose(f);
        char *rest = memchr(all, '\n', n);
        if (!rest) return;
        rest++;
        chmod(path, 0644);
        if (!(f = fopen(path, "w"))) { warn(path); return; }
        fprintf(f, "%ch%05u\n", SOH, checksum(rest, n - (size_t)(rest - all)));
        fwrite(rest, 1, n - (size_t)(rest - all), f);
        fclose(f);
        chmod(path, 0444);
        return;
    }
    char *lock = lock_file(path);
    if (!lock) return;
    if (create) {
        if (!access(path, F_OK)) { fprintf(stderr, "admin: %s already exists\n", path); status = 1; goto out; }
        memset(&s, 0, sizeof s);
        s.d = calloc(1, sizeof *s.d); s.n = 1;
        Delta *d = s.d;
        d->type = 'D'; d->serial = 1;
        int v[4] = {1, 1, 0, 0}, n = release ? parts(release, v) : 0;
        snprintf(d->sid, 32, "%d.%d", v[0], n >= 2 ? v[1] : 1);
        now_stamp(d->date, d->time);
        snprintf(d->user, 32, "%s", user_name());
        char def[64];
        snprintf(def, sizeof def, "date and time created %.8s %.8s by %.20s", d->date, d->time, d->user);
        add_comment(d, mrs, comment ? comment : def);
        push(&s.body, &s.nbody, "\001I 1");
        if (initial) {
            char **v2;
            int m = read_lines(initial, &v2);
            if (m < 0) goto out;
            for (int i = 0; i < m; i++) push(&s.body, &s.nbody, v2[i]);
            d->ins = m;
        }
        push(&s.body, &s.nbody, "\001E 1");
    } else if (load(path, &s)) goto out;
    if (set_desc) {
        s.desc = NULL; s.ndesc = 0;
        if (desc_file && *desc_file) { int m = read_lines(desc_file, &s.desc); if (m < 0) goto out; s.ndesc = m; }
    }
    for (int i = 0; i < delf->n + setf->n; i++) {          /* a new value replaces the old one */
        char name = i < delf->n ? delf->v[i][0] : setf->v[i - delf->n][0];
        for (int k = 0; k < s.nflags; k++) if (s.flags[k][0] == name) { memmove(s.flags + k, s.flags + k + 1, (size_t)(s.nflags - k - 1) * sizeof *s.flags); s.nflags--; k--; }
    }
    for (int i = 0; i < setf->n; i++) {
        const char *f = setf->v[i];
        if (!strchr("bcdfijlmnqtv", f[0])) { fprintf(stderr, "admin: unknown flag %c\n", f[0]); status = 1; goto out; }
        char l[256];
        snprintf(l, sizeof l, f[1] ? "%c %s" : "%c", f[0], f + 1);
        push(&s.flags, &s.nflags, l);
    }
    for (int i = 0; i < delu->n; i++)
        for (int k = 0; k < s.nusers; k++) if (!strcmp(s.users[k], delu->v[i])) { memmove(s.users + k, s.users + k + 1, (size_t)(s.nusers - k - 1) * sizeof *s.users); s.nusers--; k--; }
    for (int i = 0; i < addu->n; i++) push(&s.users, &s.nusers, addu->v[i]);
    save(path, &s);
out:
    unlink(lock);
}

/* ---- prs ---- */
static void lines_of(const Delta *d, char tag, FILE *out) { for (int i = 0; i < d->nextra; i++) if (d->extra[i][1] == tag) fprintf(out, "%s\n", d->extra[i] + 3); }
static void prs(const char *path, const Sfile *s, const Delta *d, const char *spec) {
    int v[4];
    parts(d->sid, v);
    const Delta *pred = by_serial(s, d->pred);
    for (const char *p = spec; *p; p++) {
        if (*p == '\\' && p[1]) { p++; putchar(*p == 'n' ? '\n' : *p == 't' ? '\t' : *p); continue; }
        if (*p != ':') { putchar(*p); continue; }
        const char *e = strchr(p + 1, ':');
        if (!e || e - p > 6) { putchar(':'); continue; }
        char k[8] = "";
        memcpy(k, p + 1, (size_t)(e - p - 1));
#define IS(x) !strcmp(k, x)
        if (IS("I")) fputs(d->sid, stdout); else if (IS("R")) printf("%d", v[0]); else if (IS("L")) printf("%d", v[1]); else if (IS("B")) printf("%d", v[2]); else if (IS("S")) printf("%d", v[3]);
        else if (IS("DT")) putchar(d->type); else if (IS("D")) fputs(d->date, stdout); else if (IS("Dy")) printf("%.2s", d->date); else if (IS("Dm")) printf("%.2s", d->date + 3); else if (IS("Dd")) printf("%.2s", d->date + 6);
        else if (IS("T")) fputs(d->time, stdout); else if (IS("Th")) printf("%.2s", d->time); else if (IS("Tm")) printf("%.2s", d->time + 3); else if (IS("Ts")) printf("%.2s", d->time + 6);
        else if (IS("P")) fputs(d->user, stdout); else if (IS("DS")) printf("%d", d->serial); else if (IS("DP")) printf("%d", d->pred);
        else if (IS("Li")) printf("%05d", d->ins); else if (IS("Ld")) printf("%05d", d->del); else if (IS("Lu")) printf("%05d", d->unch); else if (IS("DL")) printf("%05d/%05d/%05d", d->ins, d->del, d->unch);
        else if (IS("Dt")) printf("%c %s %s %s %s %d %d", d->type, d->sid, d->date, d->time, d->user, d->serial, d->pred);
        else if (IS("DI")) printf("%s", pred ? pred->sid : "");
        else if (IS("C")) lines_of(d, 'c', stdout); else if (IS("MR")) lines_of(d, 'm', stdout);
        else if (IS("UN")) for (int i = 0; i < s->nusers; i++) puts(s->users[i]);
        else if (IS("FD")) for (int i = 0; i < s->ndesc; i++) puts(s->desc[i]);
        else if (IS("FL")) for (int i = 0; i < s->nflags; i++) puts(s->flags[i]);
        else if (IS("M")) fputs(flag(s, 'm') ? flag(s, 'm') : g_name(path), stdout);
        else if (IS("Y")) fputs(flag(s, 't') ? flag(s, 't') : "none", stdout);
        else if (IS("Q")) fputs(flag(s, 'q') ? flag(s, 'q') : "none", stdout);
        else if (IS("F")) { const char *b = strrchr(path, '/'); fputs(b ? b + 1 : path, stdout); }
        else if (IS("PN")) { char full[PATH_MAX]; fputs(realpath(path, full) ? full : path, stdout); }
        else if (IS("Z")) fputs("@(#)", stdout);
        else if (IS("GB") || IS("BD")) { char *set = applied_set(s, d); Line *l; int n = extract(s, set, &l); for (int i = 0; i < n; i++) puts(s->body[l[i].body]); free(set); free(l); }
        else { putchar(':'); continue; }
#undef IS
        p = e;
    }
    putchar('\n');
}

/* ---- front end ---- */
static int utility(int argc, char **argv);
static int front_end(int argc, char **argv) {
    const char *dir = "SCCS";
    int i = 1;
    while (i < argc && argv[i][0] == '-') {
        if (!strcmp(argv[i], "-r")) i++;
        else if (!strncmp(argv[i], "-d", 2)) i++;
        else if (!strncmp(argv[i], "-p", 2)) dir = argv[i] + 2, i++;
        else die(1, "unknown option %s", argv[i]);
    }
    if (i >= argc) die(1, "usage: sccs command [options] [file...]");
    const char *cmd = argv[i++];
    char *args[256];
    int n = 0;
    const char *tool = cmd;
    if (!strcmp(cmd, "edit")) tool = "get", args[n++] = "-e";
    else if (!strcmp(cmd, "create")) tool = "admin";
    else if (!strcmp(cmd, "delget")) tool = "delta";
    else if (strcmp(cmd, "get") && strcmp(cmd, "delta") && strcmp(cmd, "unget") && strcmp(cmd, "admin") && strcmp(cmd, "prs") && strcmp(cmd, "sact") && strcmp(cmd, "rmdel") && strcmp(cmd, "val"))
        die(1, "unknown command %s", cmd);
    for (; i < argc && n < 250; i++) {
        if (argv[i][0] == '-') { args[n++] = argv[i]; continue; }
        char full[PATH_MAX];
        if (g_name(argv[i])) snprintf(full, sizeof full, "%s", argv[i]);
        else snprintf(full, sizeof full, "%s/s.%s", dir, argv[i]);
        if (!strcmp(cmd, "create")) {
            mkdir(dir, 0777);
            char *in = xrealloc(NULL, strlen(argv[i]) + 3);
            sprintf(in, "-i%s", argv[i]);
            char *one[] = {"admin", in, xstrdup(full), NULL};
            me = "admin"; optind = 0;
            utility(3, one);
            if (!status) {
                char backup[PATH_MAX];
                snprintf(backup, sizeof backup, ",%s", argv[i]);
                rename(argv[i], backup);
                me = "get"; optind = 0;
                char *two[] = {"get", "-s", xstrdup(full), NULL};
                utility(3, two);
            }
            continue;
        }
        args[n++] = xstrdup(full);
    }
    if (!strcmp(cmd, "create")) return status;
    char *call[258];
    call[0] = (char *)tool;
    memcpy(call + 1, args, (size_t)n * sizeof *args);
    call[n + 1] = NULL;
    me = tool; optind = 0;
    utility(n + 1, call);
    if (!strcmp(cmd, "delget") && !status)
        for (int k = 0; k < n; k++) if (args[k][0] != '-') { me = "get"; get(args[k], NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0); }
    return status;
}
static char *gather_comment(void) {                        /* delta without -y prompts for one */
    if (isatty(0)) fputs("comments? ", stdout), fflush(stdout);
    char *buf = NULL; size_t n = 0;
    FILE *m = open_memstream(&buf, &n);
    char line[1024];
    while (fgets(line, sizeof line, stdin)) {
        size_t l = strlen(line);
        if (l > 1 && line[l - 2] == '\\') { line[l - 2] = '\n'; line[l - 1] = 0; fputs(line, m); continue; }
        fputs(line, m);
        break;
    }
    fclose(m);
    return buf;
}
static int utility(int argc, char **argv) {
    int c;
    if (!strcmp(me, "get")) {
        const char *sid = NULL, *cutoff = NULL;
        int edit = 0, out = 0, silent = 0, keep = 0, none = 0, branch = 0, sids = 0, module = 0;
        while ((c = getopt(argc, argv, "ebpskgnmr:c:")) != -1) {
            if (c == 'e') edit = 1; else if (c == 'b') branch = 1; else if (c == 'p') out = 1; else if (c == 's') silent = 1; else if (c == 'k') keep = 1;
            else if (c == 'g') none = 1; else if (c == 'm') sids = 1; else if (c == 'n') module = 1; else if (c == 'r') sid = optarg; else if (c == 'c') cutoff = optarg; else return 1;
        }
        for (int i = optind; i < argc; i++) get(argv[i], sid, cutoff, edit, out, silent, keep, none, branch, sids, module);
    } else if (!strcmp(me, "delta")) {
        const char *sid = NULL, *mrs = NULL, *comment = NULL;
        int silent = 0, keep = 0;
        while ((c = getopt(argc, argv, "r:m:y::sn")) != -1) {
            if (c == 'r') sid = optarg; else if (c == 'm') mrs = optarg; else if (c == 'y') comment = optarg ? optarg : ""; else if (c == 's') silent = 1; else if (c == 'n') keep = 1; else return 1;
        }
        if (!comment) comment = gather_comment();
        for (int i = optind; i < argc; i++) delta(argv[i], sid, mrs, comment, silent, keep);
    } else if (!strcmp(me, "admin")) {
        int create = 0, set_desc = 0, check = 0, fix = 0;
        const char *initial = NULL, *release = NULL, *mrs = NULL, *comment = NULL, *desc = NULL;
        static List setf, delf, addu, delu;
        setf.n = delf.n = addu.n = delu.n = 0;
        while ((c = getopt(argc, argv, "ni::r:t::f:d:a:e:m:y::hz")) != -1) {
            switch (c) {
            case 'n': create = 1; break;
            case 'i': create = 1; initial = optarg ? optarg : "-"; break;
            case 'r': release = optarg; break;
            case 't': set_desc = 1; desc = optarg; break;
            case 'f': if (setf.n < 32) setf.v[setf.n++] = optarg; break;
            case 'd': if (delf.n < 32) delf.v[delf.n++] = optarg; break;
            case 'a': if (addu.n < 32) addu.v[addu.n++] = optarg; break;
            case 'e': if (delu.n < 32) delu.v[delu.n++] = optarg; break;
            case 'm': mrs = optarg; break;
            case 'y': comment = optarg ? optarg : ""; break;
            case 'h': check = 1; break;
            case 'z': fix = 1; break;
            default: return 1;
            }
        }
        for (int i = optind; i < argc; i++) admin(argv[i], create, initial, release, mrs, comment, desc, set_desc, &setf, &delf, &addu, &delu, check, fix);
    } else if (!strcmp(me, "unget")) {
        const char *sid = NULL;
        int silent = 0, keep = 0;
        while ((c = getopt(argc, argv, "r:sn")) != -1) { if (c == 'r') sid = optarg; else if (c == 's') silent = 1; else if (c == 'n') keep = 1; else return 1; }
        for (int i = optind; i < argc; i++) {
            Pending *p;
            int n = read_pending(argv[i], &p), k = pick_pending(argv[i], p, n, sid);
            if (k < 0) continue;
            if (!silent) printf("%s\n", p[k].new_);
            memmove(p + k, p + k + 1, (size_t)(n - k - 1) * sizeof *p);
            write_pending(argv[i], p, n - 1);
            if (!keep && g_name(argv[i])) unlink(g_name(argv[i]));
        }
    } else if (!strcmp(me, "sact")) {
        for (int i = 1; i < argc; i++) {
            Pending *p;
            int n = read_pending(argv[i], &p);
            if (!n) { fprintf(stderr, "sact: %s: no edit is pending\n", argv[i]); continue; }
            for (int k = 0; k < n; k++) printf("%s %s %s %s %s\n", p[k].old, p[k].new_, p[k].user, p[k].date, p[k].time);
        }
    } else if (!strcmp(me, "prs")) {
        const char *spec = NULL, *sid = NULL;
        int earlier = 0, later = 0, all = 0;
        while ((c = getopt(argc, argv, "d:r::ela")) != -1) { if (c == 'd') spec = optarg; else if (c == 'r') sid = optarg; else if (c == 'e') earlier = 1; else if (c == 'l') later = 1; else if (c == 'a') all = 1; else return 1; }
        for (int i = optind; i < argc; i++) {
            Sfile s;
            if (load(argv[i], &s)) continue;
            const Delta *d = select_delta(&s, sid, NULL);
            if (!d) { fprintf(stderr, "prs: %s: no such version\n", argv[i]); status = 1; continue; }
            if (!spec) {
                printf("%s:\n\n", argv[i]);
                if (!earlier && !later) earlier = 1;
            }
            for (int k = 0; k < s.n; k++) {
                const Delta *x = &s.d[k];
                if (x->type != 'D' && !all) continue;
                int show = (earlier && x->serial <= d->serial) || (later && x->serial >= d->serial) || (!earlier && !later && x == d);
                if (show) prs(argv[i], &s, x, spec ? spec : ":Dt:\t:DL:\nMRs:\n:MR:COMMENTS:\n:C:");
            }
        }
    } else if (!strcmp(me, "rmdel")) {
        const char *sid = NULL;
        while ((c = getopt(argc, argv, "r:")) != -1) { if (c == 'r') sid = optarg; else return 1; }
        if (!sid) die(1, "rmdel needs -r SID");
        for (int i = optind; i < argc; i++) {
            Sfile s;
            if (load(argv[i], &s)) continue;
            Delta *d = NULL;
            for (int k = 0; k < s.n; k++) if (s.d[k].type == 'D' && !strcmp(s.d[k].sid, sid)) d = &s.d[k];
            if (!d) { fprintf(stderr, "rmdel: %s: no delta %s\n", argv[i], sid); status = 1; continue; }
            int leaf = 1;
            for (int k = 0; k < s.n; k++) if (s.d[k].type == 'D' && s.d[k].pred == d->serial) leaf = 0;
            Pending *p;
            int np = read_pending(argv[i], &p), busy = 0;
            for (int k = 0; k < np; k++) busy |= !strcmp(p[k].old, sid);
            struct stat st;
            if (!leaf || busy || d->serial == 1 || (strcmp(d->user, user_name()) && !stat(argv[i], &st) && st.st_uid != getuid())) {
                fprintf(stderr, "rmdel: %s: %s cannot be removed\n", argv[i], sid); status = 1; continue;
            }
            char *lock = lock_file(argv[i]);
            if (!lock) continue;
            /* drop what this delta inserted and undo what it deleted */
            char **body = NULL; int nb = 0, skipping = 0;
            for (int k = 0; k < s.nbody; k++) {
                const char *l = s.body[k];
                if (l[0] == SOH && atoi(l + 3) == d->serial) { if (l[1] == 'I') skipping = 1; else if (l[1] == 'E') skipping = 0; continue; }
                if (!skipping || l[0] == SOH) push(&body, &nb, l);
            }
            s.body = body; s.nbody = nb;
            d->type = 'R';
            save(argv[i], &s);
            unlink(lock);
        }
    } else if (!strcmp(me, "val")) {
        const char *sid = NULL, *module = NULL, *type = NULL;
        int silent = 0, result = 0;
        while ((c = getopt(argc, argv, "sr:m:y:")) != -1) { if (c == 's') silent = 1; else if (c == 'r') sid = optarg; else if (c == 'm') module = optarg; else if (c == 'y') type = optarg; else return 0x80; }
        if (optind >= argc) return 0x80;
        for (int i = optind; i < argc; i++) {
            Sfile s;
            int code = 0;
            if (silent && !freopen("/dev/null", "w", stderr)) return 1;
            if (load(argv[i], &s)) code = access(argv[i], R_OK) ? 0x10 : 0x20;
            else {
                if (sid) { int v[4]; if (parts(sid, v) < 2) code |= 0x08; else { int found = 0; for (int k = 0; k < s.n; k++) found |= s.d[k].type == 'D' && !strcmp(s.d[k].sid, sid); if (!found) code |= 0x04; } }
                if (type && strcmp(type, flag(&s, 't') ? flag(&s, 't') : "")) code |= 0x02;
                if (module && strcmp(module, flag(&s, 'm') ? flag(&s, 'm') : g_name(argv[i]) ? g_name(argv[i]) : "")) code |= 0x01;
                if (code && !silent) fprintf(stdout, "%s: validation failed (%#x)\n", argv[i], code);
            }
            result |= code;
        }
        return result;
    }
    return status;
}
int main(int argc, char **argv) {
    char *base = strrchr(argv[0], '/');
    me = prog = base ? base + 1 : argv[0];
    if (!strcmp(me, "sccs")) return front_end(argc, argv);
    return utility(argc, argv);
}
