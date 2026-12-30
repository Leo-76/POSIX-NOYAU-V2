#include "common.h"
int main(int argc, char **argv) {
    prog = "comm";
    setlocale(LC_ALL, "");
    int show[3] = {1, 1, 1}, c;
    while ((c = getopt(argc, argv, "123")) != -1) { if (c == '?') return 2; show[c - '1'] = 0; }
    NEXT(argv, argc);
    if (argc != 2) die(2, "usage: comm [-123] file1 file2");
    FILE *f[2] = {input(argv[0]), input(argv[1])};
    if (!f[0] || !f[1]) return 1;
    char *l[2] = {0}; size_t cap[2] = {0}; int have[2];
    for (int i = 0; i < 2; i++) have[i] = getline(&l[i], &cap[i], f[i]) > 0;
    while (have[0] || have[1]) {
        for (int i = 0; i < 2; i++) if (have[i]) l[i][strcspn(l[i], "\n")] = 0;
        int d = !have[0] ? 1 : !have[1] ? -1 : strcoll(l[0], l[1]);
        int col = d < 0 ? 0 : d > 0 ? 1 : 2;
        if (show[col]) {
            for (int k = 0; k < col; k++) if (show[k]) putchar('\t');
            puts(l[d > 0]);
        }
        if (d <= 0) have[0] = getline(&l[0], &cap[0], f[0]) > 0;
        if (d >= 0) have[1] = getline(&l[1], &cap[1], f[1]) > 0;
    }
    return finish();
}
