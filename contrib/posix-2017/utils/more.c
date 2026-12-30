/* more: page through files. Commands: space, return, d, b, g, G, /pattern, n, :n, :p, =, h, q. */
#include "common.h"
#include <sys/ioctl.h>
#include <termios.h>
static int exit_at_eof, ignore_case, squeeze, clear_first, no_underline, lines_per_screen, columns = 80, tabw = 8;
static struct termios saved; static int tty = -1;
static void restore(void) { if (tty >= 0) tcsetattr(tty, TCSAFLUSH, &saved); }
static void interrupted(int s) { restore(); signal(s, SIG_DFL); raise(s); }
static int key(void) { unsigned char c; return read(tty, &c, 1) == 1 ? c : 'q'; }
typedef struct { char **v; int n; } Text;
static void load(FILE *f, Text *t) {
    char *line = NULL; size_t cap = 0; ssize_t n; int ncap = 0, blank = 0;
    t->v = NULL; t->n = 0;
    while ((n = getline(&line, &cap, f)) >= 0) {
        if (n && line[n - 1] == '\n') line[--n] = 0;
        if (squeeze && !n) { if (blank) continue; blank = 1; } else blank = 0;
        if (t->n == ncap) t->v = xrealloc(t->v, (size_t)(ncap = ncap * 2 + 256) * sizeof *t->v);
        t->v[t->n++] = xstrdup(line);
    }
    free(line);
}
static void prompt_line(const char *s) { printf("\033[7m%s\033[0m", s); fflush(stdout); }
static void erase(void) { fputs("\r\033[K", stdout); }
static int show(const Text *t, int from, int count) {
    int i = from;
    for (; i < t->n && i < from + count; i++) puts(t->v[i]);
    return i;
}
/* returns the file step: 1 next, -1 previous, 0 quit */
static int page(const Text *t, const char *name, int has_next, const char *command) {
    static regex_t re; static int have;
    int top = 0, rows = lines_per_screen - 1;
    if (clear_first) fputs("\033[H\033[2J", stdout);
    int bottom = show(t, 0, rows);
    for (;;) {
        if (bottom >= t->n && (exit_at_eof || !has_next) && exit_at_eof) return 1;
        char p[PATH_MAX + 40];
        if (bottom >= t->n) snprintf(p, sizeof p, "%s (END)", name); else snprintf(p, sizeof p, "--More--(%d%%)", t->n ? bottom * 100 / t->n : 100);
        int c;
        if (command) c = *command, command = NULL;
        else { prompt_line(p); c = key(); erase(); }
        int want = -1;
        switch (c) {
        case 'q': case 'Q': return 0;
        case ' ': case 'f': if (bottom >= t->n) return 1; bottom = show(t, bottom, rows); break;
        case '\n': case '\r': case 'j': if (bottom >= t->n) return 1; bottom = show(t, bottom, 1); break;
        case 'd': if (bottom >= t->n) return 1; bottom = show(t, bottom, rows / 2); break;
        case 'b': want = bottom - 2 * rows; break;
        case 'k': want = bottom - rows - 1; break;
        case 'g': want = 0; break;
        case 'G': want = t->n - rows; break;
        case '=': printf("line %d of %d\n", bottom, t->n); break;
        case 'h': puts("space f: next screen   return j: next line   d: half screen   b k: back\ng G: start, end   /re n: search   :n :p: next, previous file   =: position   q: quit"); break;
        case ':': { int d = key(); if (d == 'n') return 1; if (d == 'p') return -1; if (d == 'q') return 0; break; }
        case '/': case 'n': {
            if (c == '/') {
                char pat[256]; size_t n = 0; int d;
                putchar('/'); fflush(stdout);
                while ((d = key()) != '\n' && d != '\r' && n < sizeof pat - 1) {
                    if (d == 127 || d == '\b') { if (n) n--, fputs("\b \b", stdout); } else pat[n++] = (char)d, putchar(d);
                    fflush(stdout);
                }
                pat[n] = 0; erase();
                if (n) { if (have) regfree(&re); have = !regcomp(&re, pat, REG_NOSUB | (ignore_case ? REG_ICASE : 0)); }
            }
            if (!have) break;
            int i = bottom - rows + 1; if (i < 0) i = 0;
            while (i < t->n && regexec(&re, t->v[i], 0, NULL, 0)) i++;
            if (i >= t->n) puts("pattern not found"); else want = i;
            break;
        }
        }
        if (want != -1 || c == 'b' || c == 'k' || c == 'g' || c == 'G') {
            top = want < 0 ? 0 : want >= t->n ? (t->n ? t->n - 1 : 0) : want;
            fputs("\033[H\033[2J", stdout);
            bottom = show(t, top, rows);
        }
    }
}
int main(int argc, char **argv) {
    prog = "more";
    int c;
    const char *command = NULL;
    const char *env = getenv("MORE");
    if (env) { for (const char *p = env; *p; p++) { if (*p == 'e') exit_at_eof = 1; if (*p == 'i') ignore_case = 1; if (*p == 's') squeeze = 1; if (*p == 'c') clear_first = 1; if (*p == 'u') no_underline = 1; } }
    while ((c = getopt(argc, argv, "ceisun:p:t:")) != -1) {
        switch (c) {
        case 'c': clear_first = 1; break; case 'e': exit_at_eof = 1; break; case 'i': ignore_case = 1; break;
        case 's': squeeze = 1; break; case 'u': no_underline = 1; break; case 'n': lines_per_screen = (int)number(optarg, "line count"); break;
        case 'p': command = optarg; break; case 't': die(1, "tags are not supported"); default: return 1;
        }
    }
    (void)no_underline; (void)tabw;
    int files = argc - optind;
    if (!isatty(1)) {                             /* not a terminal: copy through */
        for (int i = 0; i < (files ? files : 1); i++) {
            FILE *f = input(files ? argv[optind + i] : "-");
            if (!f) continue;
            if (files > 1) printf("::::::::::::::\n%s\n::::::::::::::\n", argv[optind + i]);
            Text t; load(f, &t); release(f);
            show(&t, 0, t.n);
        }
        return finish();
    }
    tty = open("/dev/tty", O_RDONLY);
    if (tty < 0 || tcgetattr(tty, &saved)) die(1, "no controlling terminal");
    struct termios raw = saved;
    raw.c_lflag &= ~(tcflag_t)(ICANON | ECHO); raw.c_cc[VMIN] = 1; raw.c_cc[VTIME] = 0;
    atexit(restore);
    signal(SIGINT, interrupted); signal(SIGTERM, interrupted); signal(SIGQUIT, interrupted);
    tcsetattr(tty, TCSAFLUSH, &raw);
    struct winsize w;
    if (!lines_per_screen) lines_per_screen = !ioctl(1, TIOCGWINSZ, &w) && w.ws_row > 2 ? w.ws_row : 24;
    (void)columns;
    for (int i = 0; i < (files ? files : 1);) {
        const char *name = files ? argv[optind + i] : "-";
        FILE *f = input(name);
        if (!f) { i++; continue; }
        Text t; load(f, &t); release(f);
        int step = page(&t, name, i + 1 < files, command);
        if (!step) break;
        i = i + step < 0 ? 0 : i + step;
    }
    return finish();
}
