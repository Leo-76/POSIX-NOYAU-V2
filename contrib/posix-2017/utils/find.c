#include "common.h"
enum { OR, AND, NOT, NAME, PATH, TYPE, PERM, LINKS, SIZE, USER, GROUP, NOUSER, NOGROUP, ATIME, CTIME, MTIME, NEWER, PRINT, PRUNE, XDEV, DEPTH, EXEC, OK };
typedef struct Node { int op, cmp; long long n; char *s; char **argv; int argc, plus; struct Node *a, *b; char **batch; int nbatch; size_t bytes; struct Node *nextplus; } Node;
static char **av; static int ac, pos, depthfirst, xdev, follow, has_action;
static Node *plushead;
static time_t now;
static Node *mk(int op) { Node *n = xrealloc(NULL, sizeof *n); memset(n, 0, sizeof *n); n->op = op; return n; }
static const char *arg(void) { if (pos >= ac) die(1, "missing argument"); return av[pos++]; }
static void numarg(Node *n, const char *s) {
    if (*s == '+') n->cmp = 1, s++; else if (*s == '-') n->cmp = -1, s++;
    char *e; n->n = strtoll(s, &e, 10);
    if (e == s) die(1, "invalid number");
    n->s = e;
}
static Node *parse_or(void);
static Node *primary(void) {
    const char *t = arg();
    if (!strcmp(t, "(")) { Node *n = parse_or(); if (pos >= ac || strcmp(av[pos++], ")")) die(1, "missing )"); return n; }
    if (!strcmp(t, "!")) { Node *n = mk(NOT); n->a = primary(); return n; }
    Node *n;
    if (!strcmp(t, "-name")) n = mk(NAME), n->s = (char *)arg();
    else if (!strcmp(t, "-path")) n = mk(PATH), n->s = (char *)arg();
    else if (!strcmp(t, "-type")) n = mk(TYPE), n->s = (char *)arg();
    else if (!strcmp(t, "-links")) n = mk(LINKS), numarg(n, arg());
    else if (!strcmp(t, "-size")) n = mk(SIZE), numarg(n, arg());
    else if (!strcmp(t, "-atime")) n = mk(ATIME), numarg(n, arg());
    else if (!strcmp(t, "-ctime")) n = mk(CTIME), numarg(n, arg());
    else if (!strcmp(t, "-mtime")) n = mk(MTIME), numarg(n, arg());
    else if (!strcmp(t, "-user")) { n = mk(USER); const char *u = arg(); struct passwd *p = getpwnam(u); n->n = p ? (long long)p->pw_uid : number(u, "user"); }
    else if (!strcmp(t, "-group")) { n = mk(GROUP); const char *g = arg(); struct group *p = getgrnam(g); n->n = p ? (long long)p->gr_gid : number(g, "group"); }
    else if (!strcmp(t, "-nouser")) n = mk(NOUSER);
    else if (!strcmp(t, "-nogroup")) n = mk(NOGROUP);
    else if (!strcmp(t, "-newer")) { n = mk(NEWER); struct stat s; const char *f = arg(); if (stat(f, &s)) die(1, "%s: %s", f, strerror(errno)); n->n = s.st_mtim.tv_sec; n->bytes = (size_t)s.st_mtim.tv_nsec; }
    else if (!strcmp(t, "-perm")) {
        n = mk(PERM); const char *m = arg();
        if (*m == '-') n->cmp = -1, m++;
        char *e; n->n = strtol(m, &e, 8);
        if (*e || !*m) {            /* symbolic mode applied to zero */
            mode_t v = 0;
            while (*m) {
                mode_t who = 0;
                for (; *m && strchr("ugoa", *m); m++) who |= *m == 'u' ? 04700 : *m == 'g' ? 02070 : *m == 'o' ? 01007 : 07777;
                if (!who) who = 07777;
                while (*m && strchr("+-=", *m)) {
                    char op = *m++; mode_t bits = 0;
                    for (; *m && strchr("rwxst", *m); m++) bits |= *m == 'r' ? 0444 : *m == 'w' ? 0222 : *m == 'x' ? 0111 : *m == 's' ? 06000 : 01000;
                    bits &= who;
                    if (op == '+') v |= bits; else if (op == '-') v &= ~bits; else v = (v & ~who) | bits;
                }
                if (*m == ',') m++; else if (*m) die(1, "invalid mode");
            }
            n->n = v;
        }
    }
    else if (!strcmp(t, "-print")) n = mk(PRINT), has_action = 1;
    else if (!strcmp(t, "-prune")) n = mk(PRUNE);
    else if (!strcmp(t, "-xdev")) n = mk(XDEV), xdev = 1;
    else if (!strcmp(t, "-depth")) n = mk(DEPTH), depthfirst = 1;
    else if (!strcmp(t, "-exec") || !strcmp(t, "-ok")) {
        n = mk(t[1] == 'e' ? EXEC : OK); has_action = 1;
        n->argv = av + pos;
        for (;; pos++, n->argc++) {
            if (pos >= ac) die(1, "missing ; after -exec");
            if (!strcmp(av[pos], ";")) break;
            if (n->op == EXEC && n->argc && !strcmp(av[pos], "+") && !strcmp(av[pos - 1], "{}")) { n->plus = 1; n->argc--; break; }
        }
        pos++;
        if (n->plus) n->nextplus = plushead, plushead = n;
    } else die(1, "unknown primary %s", t);
    return n;
}
static Node *parse_and(void) {
    Node *l = primary();
    while (pos < ac && strcmp(av[pos], "-o") && strcmp(av[pos], ")")) {
        if (!strcmp(av[pos], "-a")) pos++;
        Node *n = mk(AND); n->a = l; n->b = primary(); l = n;
    }
    return l;
}
static Node *parse_or(void) {
    Node *l = parse_and();
    while (pos < ac && !strcmp(av[pos], "-o")) { pos++; Node *n = mk(OR); n->a = l; n->b = parse_and(); l = n; }
    return l;
}
static int run(char **argv) {
    fflush(stdout);
    pid_t p = fork();
    if (p < 0) die(1, "fork failed");
    if (!p) { execvp(argv[0], argv); fprintf(stderr, "find: %s: %s\n", argv[0], strerror(errno)); _exit(127); }
    int st;
    while (waitpid(p, &st, 0) < 0) if (errno != EINTR) return 1;
    return !WIFEXITED(st) || WEXITSTATUS(st);
}
static void flush(Node *n) {
    if (!n->nbatch) return;
    char **v = xrealloc(NULL, (size_t)(n->argc + n->nbatch + 1) * sizeof *v);
    memcpy(v, n->argv, (size_t)n->argc * sizeof *v);
    memcpy(v + n->argc, n->batch, (size_t)n->nbatch * sizeof *v);
    v[n->argc + n->nbatch] = NULL;
    if (run(v)) status = 1;
    while (n->nbatch) free(n->batch[--n->nbatch]);
    n->bytes = 0;
    free(v);
}
/* substitute every {} inside each argument */
static char *subst(const char *a, const char *path) {
    size_t n = 0, pl = strlen(path);
    for (const char *p = a; (p = strstr(p, "{}")); p += 2) n++;
    char *r = xrealloc(NULL, strlen(a) + n * pl + 1), *o = r;
    for (;;) {
        const char *p = strstr(a, "{}");
        if (!p) { strcpy(o, a); return r; }
        memcpy(o, a, (size_t)(p - a)); o += p - a;
        memcpy(o, path, pl); o += pl;
        a = p + 2;
    }
}
static int cmpnum(const Node *n, long long v) { return n->cmp > 0 ? v > n->n : n->cmp < 0 ? v < n->n : v == n->n; }
static int eval(Node *n, const char *path, const char *base, const struct stat *st, int *prune) {
    switch (n->op) {
    case AND: return eval(n->a, path, base, st, prune) && eval(n->b, path, base, st, prune);
    case OR: return eval(n->a, path, base, st, prune) || eval(n->b, path, base, st, prune);
    case NOT: return !eval(n->a, path, base, st, prune);
    case NAME: return !fnmatch(n->s, base, 0);
    case PATH: return !fnmatch(n->s, path, 0);
    case TYPE: {
        mode_t m = st->st_mode;
        switch (*n->s) {
        case 'b': return S_ISBLK(m); case 'c': return S_ISCHR(m); case 'd': return S_ISDIR(m); case 'l': return S_ISLNK(m);
        case 'p': return S_ISFIFO(m); case 'f': return S_ISREG(m); case 's': return S_ISSOCK(m);
        }
        die(1, "unknown type");
    }
    case PERM: return n->cmp ? (st->st_mode & n->n) == n->n : (st->st_mode & 07777) == n->n;
    case LINKS: return cmpnum(n, (long long)st->st_nlink);
    case SIZE: return cmpnum(n, *n->s == 'c' ? st->st_size : (st->st_size + 511) / 512);
    case ATIME: return cmpnum(n, (now - st->st_atime) / 86400);
    case CTIME: return cmpnum(n, (now - st->st_ctime) / 86400);
    case MTIME: return cmpnum(n, (now - st->st_mtime) / 86400);
    case USER: return st->st_uid == (uid_t)n->n;
    case GROUP: return st->st_gid == (gid_t)n->n;
    case NOUSER: return !getpwuid(st->st_uid);
    case NOGROUP: return !getgrgid(st->st_gid);
    case NEWER: return st->st_mtim.tv_sec > n->n || (st->st_mtim.tv_sec == n->n && st->st_mtim.tv_nsec > (long)n->bytes);
    case PRINT: puts(path); return 1;
    case PRUNE: *prune = 1; return 1;
    case XDEV: case DEPTH: return 1;
    case EXEC:
        if (n->plus) {
            n->batch = xrealloc(n->batch, (size_t)(n->nbatch + 1) * sizeof *n->batch);
            n->batch[n->nbatch++] = xstrdup(path);
            n->bytes += strlen(path) + 1;
            if (n->bytes > 100000 || n->nbatch >= 4000) flush(n);
            return 1;
        }
        /* fall through */
    default: {
        char **v = xrealloc(NULL, (size_t)(n->argc + 1) * sizeof *v);
        for (int i = 0; i < n->argc; i++) v[i] = subst(n->argv[i], path);
        v[n->argc] = NULL;
        int ok = 1;
        if (n->op == OK) {
            fprintf(stderr, "< %s ... %s >? ", v[0], path);
            int c = getchar(); ok = c == 'y' || c == 'Y';
            while (c != '\n' && c != EOF) c = getchar();
        }
        ok = ok && !run(v);
        for (int i = 0; i < n->argc; i++) free(v[i]);
        free(v);
        return ok;
    }
    }
}
struct seen { dev_t d; ino_t i; const struct seen *up; };
static void walk(Node *e, const char *path, const char *base, int top, dev_t dev, const struct seen *up) {
    struct stat st;
    int fol = follow == 2 || (follow == 1 && top);
    if ((fol ? stat : lstat)(path, &st) && !(fol && !lstat(path, &st))) { warn(path); return; }
    if (top) dev = st.st_dev;
    int prune = 0;
    if (!depthfirst) eval(e, path, base, &st, &prune);
    if (S_ISDIR(st.st_mode) && !prune && !(xdev && st.st_dev != dev)) {
        for (const struct seen *s = up; s; s = s->up) if (s->d == st.st_dev && s->i == st.st_ino) { fprintf(stderr, "find: %s: file system loop\n", path); status = 1; return; }
        DIR *d = opendir(path);
        if (!d) warn(path);
        else {
            char **names = NULL; size_t n = 0, cap = 0;
            for (struct dirent *de; (de = readdir(d));) {
                if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..")) continue;
                if (n == cap) names = xrealloc(names, (cap = cap * 2 + 32) * sizeof *names);
                names[n++] = xstrdup(de->d_name);
            }
            closedir(d);
            struct seen here = {st.st_dev, st.st_ino, up};
            for (size_t i = 0; i < n; i++) {
                char *full = xrealloc(NULL, strlen(path) + strlen(names[i]) + 2);
                sprintf(full, "%s%s%s", path, path[strlen(path) - 1] == '/' ? "" : "/", names[i]);
                walk(e, full, names[i], 0, dev, &here);
                free(full); free(names[i]);
            }
            free(names);
        }
    }
    if (depthfirst) eval(e, path, base, &st, &prune);
}
int main(int argc, char **argv) {
    prog = "find";
    setlocale(LC_CTYPE, "");
    now = time(NULL);
    int i = 1;
    for (; i < argc && (!strcmp(argv[i], "-H") || !strcmp(argv[i], "-L")); i++) follow = argv[i][1] == 'H' ? 1 : 2;
    int first = i;
    while (i < argc && argv[i][0] != '-' && strcmp(argv[i], "!") && strcmp(argv[i], "(")) i++;
    int last = i;
    if (first == last) die(1, "missing path operand");
    av = argv + i; ac = argc - i;
    Node *e = ac ? parse_or() : NULL;
    if (pos < ac) die(1, "syntax error near %s", av[pos]);
    if (!has_action) { Node *p = mk(PRINT); if (e) { Node *n = mk(AND); n->a = e; n->b = p; e = n; } else e = p; }
    for (i = first; i < last; i++) {
        char *copy = xstrdup(argv[i]);
        size_t n = strlen(copy);
        while (n > 1 && copy[n - 1] == '/') copy[--n] = 0;
        char *b = strrchr(copy, '/');
        walk(e, argv[i], b && b[1] ? b + 1 : copy, 1, 0, NULL);
        free(copy);
    }
    for (Node *n = plushead; n; n = n->nextplus) flush(n);
    return finish();
}
