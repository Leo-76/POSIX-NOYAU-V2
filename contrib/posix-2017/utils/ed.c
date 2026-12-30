/* ed: line editor. The buffer is an array of line pointers; undo keeps a copy of that array. */
#include "common.h"
#include <regex.h>
#include <setjmp.h>

typedef struct { char *text; int glob; } Line;
typedef struct { Line *v; int n, cap; int dot; int mark[26]; char *markp[26]; } Buffer;
static Buffer buf, undo_buf;
static int have_undo, modified, undo_modified, suppress, help_on, interactive, warned;
static char *filename, *prompt = "*";
static int prompting;
static const char *lasterr = "";
static jmp_buf env;
static regex_t lastre; static int have_re;
static char *last_repl, *last_shell;
static int in_global;

static void error(const char *msg) { lasterr = msg; longjmp(env, 1); }
static char *global_input;                       /* command list being run by g */
static int readch(void) {
    if (global_input) return *global_input ? (unsigned char)*global_input++ : EOF;
    return getchar();
}
/* read one line without the newline; NULL at end of input */
static char *readline_(void) {
    char *s = NULL; size_t n = 0, cap = 0; int c;
    while ((c = readch()) != EOF && c != '\n') {
        if (n + 2 > cap) s = xrealloc(s, cap = cap * 2 + 64);
        s[n++] = (char)c;
    }
    if (c == EOF && !n) return NULL;
    if (!s) s = xrealloc(NULL, 1);
    s[n] = 0;
    return s;
}

/* ---- buffer: lines are numbered from 1 ---- */
static void insert_line(int after, char *text) {
    if (buf.n + 2 > buf.cap) buf.v = xrealloc(buf.v, (size_t)(buf.cap = buf.cap * 2 + 256) * sizeof *buf.v);
    memmove(buf.v + after + 1, buf.v + after, (size_t)(buf.n - after) * sizeof *buf.v);
    buf.v[after] = (Line){text, 0};
    buf.n++; modified = 1;
}
static void delete_lines(int a, int b) {
    memmove(buf.v + a - 1, buf.v + b, (size_t)(buf.n - b) * sizeof *buf.v);
    buf.n -= b - a + 1; modified = 1;
}
static void snapshot(void) {
    if (in_global > 1) return;                   /* a whole g command undoes at once */
    if (in_global) in_global = 2;
    free(undo_buf.v);
    undo_buf = buf;
    undo_buf.v = xrealloc(NULL, (size_t)(buf.n + 1) * sizeof *buf.v);
    memcpy(undo_buf.v, buf.v, (size_t)buf.n * sizeof *buf.v);
    undo_buf.cap = buf.n + 1;
    undo_modified = modified;
    have_undo = 1;
}

/* ---- addresses ---- */
static const char *p;                            /* current command text */
static void skip(void) { while (*p == ' ' || *p == '\t') p++; }
/* read a delimited pattern or replacement; returns NULL-terminated copy */
static char *delimited(int delim, int isre, int *closed) {
    char *r = xrealloc(NULL, strlen(p) + 1), *o = r;
    int inclass = 0;
    *closed = 0;
    while (*p) {
        if (*p == delim && !inclass) { p++; *closed = 1; break; }
        if (*p == '\\' && p[1]) {
            if (p[1] == delim) { *o++ = (char)delim; p += 2; continue; }
            *o++ = *p++;
        } else if (isre && *p == '[' && !inclass) { inclass = 1; *o++ = *p++; if (*p == '^') *o++ = *p++; if (*p == ']') *o++ = *p++; continue; }
        else if (*p == ']') inclass = 0;
        *o++ = *p++;
    }
    *o = 0;
    return r;
}
static void set_re(const char *s) {
    if (!*s) { if (!have_re) error("no previous pattern"); return; }
    regex_t re;
    if (regcomp(&re, s, 0)) error("invalid pattern");
    if (have_re) regfree(&lastre);
    lastre = re; have_re = 1;
}
static int search(int from, int dir) {
    int line = from;
    for (int i = 0; i < buf.n; i++) {
        line += dir;
        if (line > buf.n) line = 1;
        if (line < 1) line = buf.n;
        if (!regexec(&lastre, buf.v[line - 1].text, 0, NULL, 0)) return line;
    }
    error("no match");
    return 0;
}
/* one address; returns 0 if there is none */
static int address(int *out, int dot) {
    skip();
    int got = 0, v = dot;
    if (isdigit((unsigned char)*p)) v = (int)strtol(p, (char **)&p, 10), got = 1;
    else if (*p == '.') p++, got = 1;
    else if (*p == '$') p++, v = buf.n, got = 1;
    else if (*p == '\'') {
        p++;
        if (!islower((unsigned char)*p)) error("invalid mark");
        char *t = buf.markp[*p++ - 'a'];
        for (v = 1; v <= buf.n && buf.v[v - 1].text != t; v++) {}
        if (!t || v > buf.n) error("undefined mark");
        got = 1;
    } else if (*p == '/' || *p == '?') {
        int d = *p++, closed;
        char *s = delimited(d, 1, &closed);
        set_re(s); free(s);
        v = search(dot, d == '/' ? 1 : -1); got = 1;
    }
    for (;;) {                                   /* offsets */
        const char *save = p;
        skip();
        if (*p == '+' || *p == '-') {
            int sign = *p++ == '+' ? 1 : -1;
            v += sign * (isdigit((unsigned char)*p) ? (int)strtol(p, (char **)&p, 10) : 1);
            got = 1;
        } else if (got && save != p && isdigit((unsigned char)*p)) v += (int)strtol(p, (char **)&p, 10);
        else { p = save; break; }
    }
    if (got && (v < 0 || v > buf.n)) error("invalid address");
    *out = v;
    return got;
}
/* parse the address range; returns the number of addresses given */
static int range(int *a, int *b) {
    int count = 0, dot = buf.dot, v;
    *a = *b = buf.dot;
    for (;;) {
        int got = address(&v, dot);
        skip();
        if (got) { *a = count ? *b : v; *b = v; count++; }
        if (*p == ',' || *p == ';') {
            if (!got) {                          /* "," is 1,$ and ";" is .,$ */
                if (!count) { v = *p == ',' ? 1 : buf.dot; *a = *b = v; count = 1; }
            }
            if (*p == ';') dot = *b;
            p++;
            const char *save = p; int w;
            if (!address(&w, dot)) { if (!got && count == 1) { *a = *b; *b = buf.n; count = 2; } else { *a = *b; count = 2; } p = save; skip(); if (*p == ',' || *p == ';') continue; break; }
            p = save;
            continue;
        }
        break;
    }
    if (count == 1) *a = *b;
    if (count > 2) count = 2;
    return count;
}

/* ---- output ---- */
static void print_line(int n, int flags) {       /* 1: number, 2: unambiguous */
    const char *s = buf.v[n - 1].text;
    if (flags & 1) printf("%d\t", n);
    if (!(flags & 2)) { puts(s); return; }
    int col = 0;
    for (const unsigned char *c = (const unsigned char *)s; *c; c++) {
        char out[8];
        const char *esc = strchr("\\\a\b\f\r\t\v", *c);
        if (esc) snprintf(out, sizeof out, "\\%c", "\\abfrtv"[esc - "\\\a\b\f\r\t\v"]);
        else if (*c == '$') strcpy(out, "\\$");
        else if (*c < 32 || *c >= 127) snprintf(out, sizeof out, "\\%03o", *c);
        else out[0] = (char)*c, out[1] = 0;
        if (col + (int)strlen(out) > 71) { puts("\\"); col = 0; }
        fputs(out, stdout); col += (int)strlen(out);
    }
    puts("$");
}
static int suffix(void) {                        /* trailing l, n, p */
    int f = 0;
    for (;; p++) {
        if (*p == 'p') f |= 4; else if (*p == 'n') f |= 5; else if (*p == 'l') f |= 6; else break;
    }
    skip();
    if (*p) error("invalid command suffix");
    return f;
}
static void finish_cmd(int flags) { if (flags && buf.dot) print_line(buf.dot, flags & 3); }

/* ---- files ---- */
static long load(const char *name, int after) {
    FILE *f;
    if (*name == '!') f = popen(name + 1, "r");
    else f = fopen(name, "r");
    if (!f) { fprintf(stderr, "%s: %s\n", name, strerror(errno)); error("cannot open input file"); }
    long bytes = 0; char *line = NULL; size_t cap = 0; ssize_t n;
    while ((n = getline(&line, &cap, f)) >= 0) {
        bytes += n;
        if (n && line[n - 1] == '\n') line[--n] = 0;
        else { bytes++; if (!suppress) puts("newline appended"); }
        insert_line(after, xstrdup(line));
        buf.dot = ++after;
    }
    free(line);
    if (*name == '!') pclose(f); else fclose(f);
    return bytes;
}
static long save(const char *name, int a, int b, const char *mode) {
    FILE *f = *name == '!' ? popen(name + 1, "w") : fopen(name, mode);
    if (!f) { fprintf(stderr, "%s: %s\n", name, strerror(errno)); error("cannot open output file"); }
    long bytes = 0;
    for (int i = a; i <= b && i; i++) bytes += fprintf(f, "%s\n", buf.v[i - 1].text);
    int bad = *name == '!' ? pclose(f) < 0 : fclose(f) != 0;
    if (bad) error("write error");
    return bytes;
}
static const char *file_argument(void) {
    if (*p && *p != ' ' && *p != '\t') error("unexpected command suffix");
    skip();
    return p;
}

/* ---- substitute ---- */
static void substitute(int a, int b, int *flags) {
    int delim = *p;
    int which = 1, global_ = 0, closed = 0, repeat = !delim || delim == ' ';
    static int last_which = 1, last_global = 0;
    if (!repeat) {
        p++;
        char *re = delimited(delim, 1, &closed);
        set_re(re); free(re);
        if (!closed) error("missing delimiter");
        char *repl = delimited(delim, 0, &closed);
        /* a newline in the replacement is written as backslash-newline */
        while (!closed && *repl && repl[strlen(repl) - 1] == '\\') {
            char *more = readline_();
            if (!more) break;
            const char *save = p;
            p = more;
            char *rest = delimited(delim, 0, &closed);
            size_t l = strlen(repl);
            repl = xrealloc(repl, l + strlen(rest) + 2);
            repl[l - 1] = '\n'; strcpy(repl + l, rest);
            free(rest);
            static char *keep; free(keep); keep = xstrdup(closed ? p : "");
            p = closed ? keep : save;
            free(more);
        }
        if (!strcmp(repl, "%")) { if (!last_repl) error("no previous substitution"); free(repl); repl = xstrdup(last_repl); }
        free(last_repl); last_repl = repl;
        if (!closed) *flags |= 4;
    } else if (!last_repl || !have_re) error("no previous substitution");
    else global_ = last_global, which = last_which;
    for (;; p++) {
        if (*p == 'g') global_ = 1;
        else if (isdigit((unsigned char)*p)) { which = (int)strtol(p, (char **)&p, 10); p--; }
        else if (*p == 'p') *flags |= 4; else if (*p == 'n') *flags |= 5; else if (*p == 'l') *flags |= 6;
        else break;
    }
    skip();
    if (*p) error("invalid command suffix");
    last_which = which; last_global = global_;
    int any = 0;
    snapshot();
    for (int i = a; i <= b; i++) {
        const char *s = buf.v[i - 1].text, *q = s;
        char *out = NULL; size_t len = 0;
        FILE *m = open_memstream(&out, &len);
        regmatch_t rm[10];
        int count = 0, did = 0;
        const char *lastend = NULL;
        while (!regexec(&lastre, q, 10, rm, q != s ? REG_NOTBOL : 0)) {
            if (rm[0].rm_so == rm[0].rm_eo && q + rm[0].rm_so == lastend) {
                if (!*q) break;
                putc(*q++, m);
                continue;
            }
            fwrite(q, 1, (size_t)rm[0].rm_so, m);
            lastend = q + rm[0].rm_eo;
            if (++count == which || (global_ && count > which)) {
                did = 1;
                for (const char *r = last_repl; *r; r++) {
                    int g = -1;
                    if (*r == '&') g = 0;
                    else if (*r == '\\' && r[1]) { r++; if (isdigit((unsigned char)*r)) g = *r - '0'; else putc(*r, m); if (g < 0) continue; }
                    else { putc(*r, m); continue; }
                    if (rm[g].rm_so >= 0) fwrite(q + rm[g].rm_so, 1, (size_t)(rm[g].rm_eo - rm[g].rm_so), m);
                }
            } else fwrite(q + rm[0].rm_so, 1, (size_t)(rm[0].rm_eo - rm[0].rm_so), m);
            int empty = rm[0].rm_so == rm[0].rm_eo;
            q += rm[0].rm_eo;
            if (did && !global_) break;
            if (empty) { if (!*q) break; putc(*q++, m); }
        }
        fputs(q, m);
        fclose(m);
        if (!did) { free(out); continue; }
        any = 1;
        /* the result may contain newlines: split into several lines */
        char *part = out, *nl = strchr(part, '\n');
        if (nl) *nl = 0;
        buf.v[i - 1].text = xstrdup(part); modified = 1;
        buf.dot = i;
        while (nl) {
            part = nl + 1; nl = strchr(part, '\n');
            if (nl) *nl = 0;
            insert_line(i, xstrdup(part));
            i++; b++; buf.dot = i;
        }
        free(out);
    }
    if (!any && !in_global) error("no match");
}

/* ---- commands ---- */
static void input_mode(int after) {
    buf.dot = after;
    char *s;
    while ((s = readline_())) {
        if (!strcmp(s, ".")) { free(s); break; }
        insert_line(after, s);
        buf.dot = ++after;
    }
    if (!buf.dot && buf.n) buf.dot = 1;
}
static int execute(char *line);
static void global_cmd(int a, int b, int invert, int interactive_g) {
    if (in_global) error("cannot nest global commands");
    int delim = *p;
    if (!delim || delim == ' ') error("invalid pattern delimiter");
    p++;
    int closed;
    char *re = delimited(delim, 1, &closed);
    set_re(re); free(re);
    /* the command list may continue on following lines */
    char *cmds = xstrdup(p);
    while (*cmds && cmds[strlen(cmds) - 1] == '\\') {
        char *more = readline_();
        if (!more) break;
        size_t l = strlen(cmds);
        cmds = xrealloc(cmds, l + strlen(more) + 2);
        cmds[l - 1] = '\n'; strcpy(cmds + l, more);
        free(more);
    }
    for (int i = 0; i < buf.n; i++) buf.v[i].glob = i >= a - 1 && i < b && (!regexec(&lastre, buf.v[i].text, 0, NULL, 0)) != invert;
    in_global = 1;
    static char *previous;
    for (;;) {
        int i = 0;
        while (i < buf.n && !buf.v[i].glob) i++;
        if (i == buf.n) break;
        buf.v[i].glob = 0;
        buf.dot = i + 1;
        char *list = cmds;
        if (interactive_g) {
            print_line(buf.dot, 0);
            char *in = readline_();
            if (!in) break;
            if (!*in) { free(in); continue; }
            if (!strcmp(in, "&")) { if (!previous) error("no previous command"); free(in); }
            else { free(previous); previous = in; }
            list = previous;
        } else if (!*list) list = "p";
        char *copy = xstrdup(list);
        global_input = copy;
        char *one;
        while (*global_input && (one = readline_())) { execute(one); free(one); }
        global_input = NULL;
        free(copy);
    }
    free(cmds);
    in_global = 0;
}
static int execute(char *text) {
    p = text;
    int a, b, n = range(&a, &b);
    skip();
    int cmd = *p ? *p++ : 0;
    int flags = 0;
#define NEEDLINES() do { if (a < 1 || b > buf.n || a > b) error("invalid address"); } while (0)
#define NOADDR() do { if (n) error("unexpected address"); } while (0)
    if (cmd != 'q' && cmd != 'e') warned = 0;
    switch (cmd) {
    case 0:
        if (!n) b = buf.dot + 1;
        if (b < 1 || b > buf.n) error("invalid address");
        buf.dot = b; print_line(b, 0);
        break;
    case 'p': case 'n': case 'l': {
        p--; flags = suffix(); NEEDLINES();
        for (int i = a; i <= b; i++) print_line(i, flags & 3), buf.dot = i;
        break;
    }
    case 'a': flags = suffix(); snapshot(); input_mode(b); finish_cmd(flags); break;
    case 'i': flags = suffix(); snapshot(); input_mode(b ? b - 1 : 0); finish_cmd(flags); break;
    case 'c': {
        flags = suffix();
        if (!a && !b) a = b = 1;
        if (b > buf.n) b = buf.n;
        snapshot();
        if (a <= b) delete_lines(a, b);
        input_mode(a - 1);
        if (buf.dot == a - 1 && buf.n) buf.dot = a <= buf.n ? a : buf.n;
        finish_cmd(flags);
        break;
    }
    case 'd':
        flags = suffix(); NEEDLINES(); snapshot();
        delete_lines(a, b);
        buf.dot = a <= buf.n ? a : buf.n;
        finish_cmd(flags);
        break;
    case 'j': {
        flags = suffix();
        if (n < 2) a = buf.dot, b = n ? b : buf.dot + 1, a = n ? b : a, b = n ? b : b;
        NEEDLINES();
        if (a == b) break;
        size_t len = 0;
        for (int i = a; i <= b; i++) len += strlen(buf.v[i - 1].text);
        char *s = xrealloc(NULL, len + 1); *s = 0;
        for (int i = a; i <= b; i++) strcat(s, buf.v[i - 1].text);
        snapshot();
        delete_lines(a, b);
        insert_line(a - 1, s);
        buf.dot = a;
        finish_cmd(flags);
        break;
    }
    case 'm': case 't': {
        int dest;
        if (!address(&dest, buf.dot)) error("destination expected");
        flags = suffix(); NEEDLINES(); snapshot();
        int count = b - a + 1;
        if (cmd == 'm' && dest >= a && dest < b) error("invalid destination");
        Line *tmp = xrealloc(NULL, (size_t)count * sizeof *tmp);
        memcpy(tmp, buf.v + a - 1, (size_t)count * sizeof *tmp);
        if (cmd == 'm') { delete_lines(a, b); if (dest >= b) dest -= count; }
        for (int i = 0; i < count; i++) insert_line(dest + i, cmd == 'm' ? tmp[i].text : xstrdup(tmp[i].text));
        buf.dot = dest + count;
        free(tmp);
        finish_cmd(flags);
        break;
    }
    case 's': NEEDLINES(); substitute(a, b, &flags); finish_cmd(flags); break;
    case 'k':
        if (!islower((unsigned char)*p)) error("invalid mark");
        { int m = *p++ - 'a'; flags = suffix(); if (b < 1) error("invalid address"); buf.markp[m] = buf.v[b - 1].text; }
        finish_cmd(flags);
        break;
    case '=': flags = suffix(); printf("%d\n", n ? b : buf.n); finish_cmd(flags); break;
    case 'u': {
        flags = suffix(); NOADDR();
        if (!have_undo || in_global) error("nothing to undo");
        Buffer t = buf; buf = undo_buf; undo_buf = t;
        int m = modified; modified = undo_modified; undo_modified = m;
        finish_cmd(flags);
        break;
    }
    case 'r': {
        const char *name = file_argument();
        if (!n) b = buf.n;
        if (!*name) name = filename;
        if (!name || !*name) error("no current filename");
        if (!filename && *name != '!') filename = xstrdup(name);
        snapshot();
        long bytes = load(name, b);
        if (!suppress) printf("%ld\n", bytes);
        break;
    }
    case 'e': case 'E': {
        NOADDR();
        if (cmd == 'e' && modified && !warned) { warned = 1; error("warning: buffer modified"); }
        const char *name = file_argument();
        if (!*name) name = filename;
        if (!name || !*name) error("no current filename");
        char *copy = xstrdup(name);
        if (*copy != '!') { free(filename); filename = xstrdup(copy); }
        buf.n = 0; buf.dot = 0; have_undo = 0; memset(buf.markp, 0, sizeof buf.markp);
        long bytes = load(copy, 0);
        modified = 0; warned = 0;
        if (!suppress) printf("%ld\n", bytes);
        free(copy);
        break;
    }
    case 'f': {
        NOADDR();
        const char *name = file_argument();
        if (*name) { if (*name == '!') error("invalid redirection"); free(filename); filename = xstrdup(name); }
        if (!filename) error("no current filename");
        puts(filename);
        break;
    }
    case 'w': {
        int quit = 0;
        if (*p == 'q') p++, quit = 1;
        const char *name = file_argument();
        if (!n) a = buf.n ? 1 : 0, b = buf.n;
        else NEEDLINES();
        if (!*name) name = filename;
        if (!name || !*name) error("no current filename");
        if (!filename && *name != '!') filename = xstrdup(name);
        long bytes = save(name, a, b, "w");
        if (a <= 1 && b == buf.n) modified = 0;
        if (!suppress) printf("%ld\n", bytes);
        if (quit) exit(0);
        break;
    }
    case 'q': case 'Q':
        NOADDR(); suffix();
        if (cmd == 'q' && modified && !warned) { warned = 1; error("warning: buffer modified"); }
        exit(0);
    case 'g': case 'v': case 'G': case 'V':
        if (!n) a = 1, b = buf.n;
        NEEDLINES();
        snapshot();
        global_cmd(a, b, cmd == 'v' || cmd == 'V', cmd == 'G' || cmd == 'V');
        break;
    case 'h': suffix(); NOADDR(); if (*lasterr) puts(lasterr); break;
    case 'H': suffix(); NOADDR(); help_on = !help_on; if (help_on && *lasterr) puts(lasterr); break;
    case 'P': suffix(); NOADDR(); prompting = !prompting; break;
    case '!': {
        NOADDR();
        char *command = NULL; size_t len = 0;
        FILE *m = open_memstream(&command, &len);
        const char *q = p;
        int expanded = 0;
        if (*q == '!') { if (!last_shell) error("no previous command"); fputs(last_shell, m); q++; expanded = 1; }
        for (; *q; q++) {
            if (*q == '\\' && q[1] == '%') putc('%', m), q++;
            else if (*q == '%') { if (!filename) error("no current filename"); fputs(filename, m); expanded = 1; }
            else putc(*q, m);
        }
        fclose(m);
        free(last_shell); last_shell = command;
        if (expanded) puts(command);
        fflush(stdout);
        if (system(command) < 0) error("cannot run shell");
        if (!suppress) puts("!");
        break;
    }
    default: error("unknown command");
    }
    return 0;
}

int main(int argc, char **argv) {
    prog = "ed";
    setlocale(LC_CTYPE, "");
    int i = 1;
    for (; i < argc && argv[i][0] == '-'; i++) {
        if (!strcmp(argv[i], "-s") || !strcmp(argv[i], "-")) suppress = 1;
        else if (!strcmp(argv[i], "-p") && i + 1 < argc) prompt = argv[++i], prompting = 1;
        else if (!strcmp(argv[i], "--")) { i++; break; }
        else die(2, "usage: ed [-p string] [-s] [file]");
    }
    interactive = isatty(0);
    setvbuf(stdin, NULL, _IONBF, 0);
    static int status;
    if (i < argc) {
        filename = xstrdup(argv[i]);
        if (!setjmp(env)) {
            long bytes = load(filename, 0);
            if (!suppress) printf("%ld\n", bytes);
        }
        modified = 0;
    }
    if (setjmp(env)) {
        puts("?");
        if (help_on) puts(lasterr);
        in_global = 0; global_input = NULL;
        fflush(stdout);
        status = 1;
        /* in a script, the first error ends the session */
        if (!interactive && strcmp(lasterr, "warning: buffer modified")) {
            struct stat st;
            if (!fstat(0, &st) && S_ISREG(st.st_mode)) return 1;
        }
    }
    for (;;) {
        if (prompting) fputs(prompt, stdout);
        fflush(stdout);
        char *line = readline_();
        if (!line) {
            if (modified && !warned) { warned = 1; lasterr = "warning: buffer modified"; puts("?"); fflush(stdout); if (!interactive) return 1; continue; }
            break;
        }
        execute(line);
        free(line);
    }
    return status;
}
