/* Shared helpers for the utilities. */
#ifndef P17_COMMON_H
#define P17_COMMON_H
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <grp.h>
#include <limits.h>
#include <locale.h>
#include <pwd.h>
#include <regex.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static const char *prog = "p17";
static int status;                       /* exit status accumulated by warn() */
__attribute__((unused)) static void warn(const char *what) {
    fprintf(stderr, "%s: %s: %s\n", prog, what, strerror(errno));
    status = 1;
}
__attribute__((unused, noreturn)) static void die(int code, const char *fmt, ...) {
    va_list ap;
    fprintf(stderr, "%s: ", prog);
    va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
    fputc('\n', stderr);
    exit(code);
}
__attribute__((unused)) static void *xrealloc(void *p, size_t n) {
    p = realloc(p, n ? n : 1);
    if (!p) die(2, "out of memory");
    return p;
}
__attribute__((unused)) static char *xstrdup(const char *s) { return strcpy(xrealloc(NULL, strlen(s) + 1), s); }
/* "-" or a null name means standard input */
__attribute__((unused)) static FILE *input(const char *name) {
    if (!name || !strcmp(name, "-")) return stdin;
    FILE *f = fopen(name, "r");
    if (!f) warn(name);
    return f;
}
__attribute__((unused)) static void release(FILE *f) {
    if (ferror(f)) warn("read error");
    if (f != stdin) fclose(f); else clearerr(f);
}
__attribute__((unused)) static long number(const char *s, const char *what) {
    char *e;
    errno = 0;
    long v = strtol(s, &e, 10);
    if (!*s || *e || errno) die(2, "invalid %s: %s", what, s);
    return v;
}
__attribute__((unused)) static int finish(void) {
    if (fflush(stdout) || ferror(stdout)) { fprintf(stderr, "%s: write error\n", prog); return status > 1 ? status : 1; }
    return status;
}
#define NEXT(argv, argc) (argc -= optind, argv += optind)
#endif
