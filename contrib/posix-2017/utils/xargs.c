#include "common.h"
static char *repl; static long maxargs, maxlines, maxbytes = 100000;
static int trace, prompt, exact;
/* read one argument; *eol is set when the logical input line ended */
static char *next(int *eol, const char *eofstr) {
    static char *buf; static size_t cap;
    static int done;
    size_t n = 0; int c, quote = 0, any = 0;
#define ADD(x) do { if (n + 1 >= cap) buf = xrealloc(buf, cap = cap * 2 + 256); buf[n++] = (char)(x); any = 1; } while (0)
    *eol = 0;
    if (done) return NULL;
    do c = getchar(); while (isblank(c) || c == '\n');
    for (; c != EOF; c = getchar()) {
        if (quote) {
            if (c == quote) quote = 0; else if (c == '\n') die(1, "unterminated quote"); else ADD(c);
        } else if (c == '\'' || c == '"') quote = c, any = 1;
        else if (c == '\\') { c = getchar(); if (c == EOF) break; ADD(c); }
        else if (c == '\n') { *eol = 1; break; }
        else if (isblank(c) && !repl) {
            int d;
            while (isblank(d = getchar())) {}
            if (d == '\n') *eol = !maxlines;          /* with -L a trailing blank joins the next line */
            else if (d != EOF) ungetc(d, stdin);
            break;
        } else ADD(c);
    }
    if (quote) die(1, "unterminated quote");
    if (c == EOF) done = 1, *eol = 1;
    if (!any) return NULL;
    ADD(0); buf[n - 1] = 0;
    if (eofstr && !strcmp(buf, eofstr)) { done = 1; return NULL; }
    return buf;
}
static int invoke(char **v) {
    if (trace || prompt) {
        for (int i = 0; v[i]; i++) fprintf(stderr, "%s%s", i ? " " : "", v[i]);
        if (prompt) {
            fputs("?...", stderr);
            FILE *t = fopen("/dev/tty", "r");
            if (!t) die(1, "cannot open terminal");
            int c = fgetc(t); fclose(t);
            if (c != 'y' && c != 'Y') return 0;
        } else fputc('\n', stderr);
    }
    pid_t p = fork();
    if (p < 0) die(1, "fork failed");
    if (!p) { execvp(v[0], v); int e = errno; fprintf(stderr, "xargs: %s: %s\n", v[0], strerror(e)); _exit(e == ENOENT ? 127 : 126); }
    int st;
    while (waitpid(p, &st, 0) < 0) if (errno != EINTR) die(1, "wait failed");
    if (WIFSIGNALED(st)) die(125, "command terminated by signal");
    int code = WEXITSTATUS(st);
    if (code == 255) die(124, "command exited with status 255");
    if (code == 126 || code == 127) exit(code);
    if (code) status = 123;
    return 0;
}
int main(int argc, char **argv) {
    prog = "xargs";
    const char *eofstr = NULL; int c;
    while ((c = getopt(argc, argv, "+E:I:L:n:ps:tx")) != -1) {
        switch (c) {
        case 'E': eofstr = optarg; break; case 'I': repl = optarg; maxargs = maxlines = 0; exact = 1; break;
        case 'L': maxlines = number(optarg, "number"); maxargs = 0; repl = NULL; exact = 1; break;
        case 'n': maxargs = number(optarg, "number"); maxlines = 0; repl = NULL; break;
        case 'p': prompt = trace = 1; break; case 's': maxbytes = number(optarg, "size"); break;
        case 't': trace = 1; break; case 'x': exact = 1; break;
        default: return 1;
        }
    }
    NEXT(argv, argc);
    static char *echo[] = {"echo"};
    if (!argc) argv = echo, argc = 1;
    char **v = NULL; size_t cap = 0;
    int n = 0, lines = 0, eol;
    size_t fixed = 0, bytes = 0;
    for (int i = 0; i < argc; i++) fixed += strlen(argv[i]) + 1;
    char *a;
    if (repl) {
        while ((a = next(&eol, eofstr))) {
            char **w = xrealloc(NULL, (size_t)(argc + 1) * sizeof *w);
            for (int i = 0; i < argc; i++) {
                size_t count = 0, rl = strlen(repl), al = strlen(a);
                for (char *p = argv[i]; (p = strstr(p, repl)); p += rl) count++;
                char *o = w[i] = xrealloc(NULL, strlen(argv[i]) + count * al + 1), *s = argv[i], *p;
                while ((p = strstr(s, repl))) { memcpy(o, s, (size_t)(p - s)); o += p - s; memcpy(o, a, al); o += al; s = p + rl; }
                strcpy(o, s);
            }
            w[argc] = NULL;
            invoke(w);
            for (int i = 0; i < argc; i++) free(w[i]);
            free(w);
        }
        return status;
    }
    int ran = 0;
#define EMIT() do { v[argc + n] = NULL; invoke(v); ran = 1; while (n) free(v[argc + --n]); bytes = 0; lines = 0; } while (0)
    cap = (size_t)argc + 64;
    v = xrealloc(NULL, cap * sizeof *v);
    memcpy(v, argv, (size_t)argc * sizeof *v);
    while ((a = next(&eol, eofstr))) {
        size_t l = strlen(a) + 1;
        if (n && fixed + bytes + l > (size_t)maxbytes) { if (exact && (maxargs || maxlines)) die(1, "argument list too long"); EMIT(); }
        if (fixed + l > (size_t)maxbytes) die(1, "argument too long");
        if ((size_t)(argc + n + 2) > cap) v = xrealloc(v, (cap *= 2) * sizeof *v);
        v[argc + n++] = xstrdup(a); bytes += l;
        lines += eol;
        if ((maxargs && n >= maxargs) || (maxlines && lines >= maxlines)) EMIT();
    }
    if (n || !ran) EMIT();
    return status;
}
