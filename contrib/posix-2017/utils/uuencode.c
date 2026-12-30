#include "common.h"
static const char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static char enc(int v) { v &= 63; return v ? (char)(v + 32) : '`'; }
int main(int argc, char **argv) {
    prog = "uuencode";
    int base64 = 0, c;
    while ((c = getopt(argc, argv, "m")) != -1) { if (c != 'm') return 1; base64 = 1; }
    NEXT(argv, argc);
    if (argc < 1 || argc > 2) die(1, "usage: uuencode [-m] [file] decode_pathname");
    FILE *f = input(argc == 2 ? argv[0] : NULL);
    if (!f) return 1;
    struct stat st;
    unsigned mode = 0666;
    if (argc == 2 && !stat(argv[0], &st)) mode = st.st_mode & 0777;
    else { mode_t m = umask(0); umask(m); mode = 0666 & ~m; }
    printf("begin%s %o %s\n", base64 ? "-base64" : "", mode, argv[argc - 1]);
    unsigned char buf[57];
    size_t n, want = base64 ? 57 : 45;
    while ((n = fread(buf, 1, want, f)) > 0) {
        if (!base64) putchar(enc((int)n));
        for (size_t i = 0; i < n; i += 3) {
            unsigned v = (unsigned)buf[i] << 16 | (i + 1 < n ? buf[i + 1] << 8 : 0) | (i + 2 < n ? buf[i + 2] : 0);
            for (int k = 0; k < 4; k++) {
                int s = (int)(v >> (18 - 6 * k)) & 63;
                if (base64) putchar((size_t)k > n - i ? '=' : b64[s]);
                else putchar(enc(s));
            }
        }
        putchar('\n');
    }
    puts(base64 ? "====" : "`\nend");
    release(f);
    return finish();
}
