/* what: print the text following each "@(#)" identification string. */
#include "common.h"
int main(int argc, char **argv) {
    prog = "what";
    int first_only = 0, i = 1, found = 0;
    if (i < argc && !strcmp(argv[i], "-s")) first_only = 1, i++;
    for (; i < argc; i++) {
        FILE *f = input(argv[i]);
        if (!f) continue;
        printf("%s:\n", argv[i]);
        int c, state = 0;
        while ((c = getc(f)) != EOF) {
            if (c == "@(#)"[state]) {
                if (++state < 4) continue;
                putchar('\t');
                while ((c = getc(f)) != EOF && c && c != '\n' && c != '"' && c != '>' && c != '\\') putchar(c);
                putchar('\n');
                found = 1; state = 0;
                if (first_only) break;
            } else state = c == '@';
        }
        release(f);
    }
    finish();
    return found ? 0 : 1;
}
