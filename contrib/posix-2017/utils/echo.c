#include "common.h"
/* XSI echo: backslash escapes are processed, \c stops output; no options. */
int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (i > 1) putchar(' ');
        for (char *p = argv[i]; *p; p++) {
            if (*p != '\\' || !p[1]) { putchar(*p); continue; }
            switch (*++p) {
            case 'a': putchar('\a'); break; case 'b': putchar('\b'); break;
            case 'c': return finish();
            case 'f': putchar('\f'); break; case 'n': putchar('\n'); break;
            case 'r': putchar('\r'); break; case 't': putchar('\t'); break;
            case 'v': putchar('\v'); break; case '\\': putchar('\\'); break;
            case '0': { int v = 0; for (int k = 0; k < 3 && p[1] >= '0' && p[1] <= '7'; k++) v = v * 8 + *++p - '0'; putchar(v); break; }
            default: putchar('\\'); putchar(*p);
            }
        }
    }
    putchar('\n');
    return finish();
}
