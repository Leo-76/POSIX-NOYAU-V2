/* asa: interpret FORTRAN carriage-control characters in column 1. */
#include "common.h"
static void run(FILE *f) {
    char *line = NULL; size_t cap = 0; ssize_t n;
    static int started;
    while ((n = getline(&line, &cap, f)) >= 0) {
        if (n && line[n - 1] == '\n') line[--n] = 0;
        char c = n ? line[0] : ' ';
        if (c == '+') { if (started) putchar('\r'); }
        else {
            if (started) putchar('\n');
            if (c == '0') putchar('\n'); else if (c == '-') fputs("\n\n", stdout); else if (c == '1') putchar('\f');
        }
        if (n > 1) fputs(line + 1, stdout);
        started = 1;
    }
    free(line);
}
int main(int argc, char **argv) {
    prog = "asa";
    if (argc < 2) run(stdin);
    else for (int i = 1; i < argc; i++) { FILE *f = input(argv[i]); if (f) run(f), release(f); }
    putchar('\n');
    return finish();
}
