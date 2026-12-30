/* tabs: set terminal tab stops (ANSI/VT100 sequences). */
#include "common.h"
int main(int argc, char **argv) {
    prog = "tabs";
    int stops[160], n = 0, step = -1, i = 1;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        const char *a = argv[i] + 1;
        static const struct { const char *name, *list; } preset[] = {{"a", "1,10,16,36,72"}, {"a2", "1,10,16,40,72"}, {"c", "1,8,12,16,20,55"}, {"c2", "1,6,10,14,49"},
            {"c3", "1,6,10,14,18,22,26,30,34,38,42,46,50,54,58,62,67"}, {"f", "1,7,11,15,19,23"}, {"p", "1,5,9,13,17,21,25,29,33,37,41,45,49,53,57,61"}, {"s", "1,10,55"}, {"u", "1,12,20,44"}};
        if (*a == 'T') { if (!a[1]) i++; continue; }
        if (*a == '-') { i++; break; }
        if (isdigit((unsigned char)*a)) { step = atoi(a); continue; }
        size_t k = 0; while (k < sizeof preset / sizeof *preset && strcmp(a, preset[k].name)) k++;
        if (k == sizeof preset / sizeof *preset) die(1, "unknown option: -%s", a);
        for (const char *p = preset[k].list; *p; p += *p == ',') stops[n++] = (int)strtol(p, (char **)&p, 10);
    }
    for (; i < argc; i++)
        for (char *t = strtok(argv[i], ", "); t; t = strtok(NULL, ", ")) {
            int v = atoi(t[0] == '+' ? t + 1 : t);
            if (t[0] == '+' && n) v += stops[n - 1];
            if (v <= 0 || (n && v <= stops[n - 1]) || n == 160) die(1, "bad tab list");
            stops[n++] = v;
        }
    if (!n && step < 0) step = 8;
    if (step > 0) for (int c = 1; c <= 160 && n < 160; c += step) stops[n++] = c;
    fputs("\033[3g\r", stdout);                 /* clear all stops */
    int at = 1;
    for (int k = 0; k < n; k++) {
        for (; at < stops[k]; at++) putchar(' ');
        fputs("\033H", stdout);
    }
    putchar('\r');
    return finish();
}
