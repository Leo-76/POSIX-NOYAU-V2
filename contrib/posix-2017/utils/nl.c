#include "common.h"
struct style { char type; regex_t re; };
static void style(struct style *s, const char *a) {
    s->type = *a;
    if (*a == 'p') { if (regcomp(&s->re, a + 1, REG_NOSUB)) die(2, "bad expression"); }
    else if (!strchr("atn", *a) || !*a) die(2, "bad numbering type: %s", a);
}
int main(int argc, char **argv) {
    prog = "nl";
    struct style h = {.type = 'n'}, b = {.type = 't'}, ft = {.type = 'n'};
    long start = 1, inc = 1, width = 6, join = 1;
    const char *sep = "\t", *fmt = "rn";
    char delim[3] = "\\:";
    int restart = 1, c;
    while ((c = getopt(argc, argv, "b:d:f:h:i:l:n:ps:v:w:")) != -1) {
        switch (c) {
        case 'b': style(&b, optarg); break; case 'h': style(&h, optarg); break; case 'f': style(&ft, optarg); break;
        case 'd': delim[0] = optarg[0]; if (optarg[0] && optarg[1]) delim[1] = optarg[1]; break;
        case 'i': inc = number(optarg, "increment"); break; case 'l': join = number(optarg, "blank join"); break;
        case 'n': fmt = optarg; break; case 'p': restart = 0; break; case 's': sep = optarg; break;
        case 'v': start = number(optarg, "start"); break; case 'w': width = number(optarg, "width"); break;
        default: return 2;
        }
    }
    FILE *f = input(optind < argc ? argv[optind] : NULL);
    if (!f) return 1;
    char *line = NULL; size_t cap = 0; ssize_t len;
    long n = start, blanks = 0;
    struct style *cur = &b;
    while ((len = getline(&line, &cap, f)) > 0) {
        if (line[len - 1] == '\n') line[--len] = 0;
        int sect = 0;
        for (const char *p = line; sect < 4 && p[0] == delim[0] && p[1] == delim[1]; p += 2) sect++;
        if (sect >= 1 && sect <= 3 && len == 2 * sect) {
            cur = sect == 3 ? &h : sect == 2 ? &b : &ft;
            if (sect == 3 && restart) n = start;
            putchar('\n');
            continue;
        }
        int num = cur->type == 'a' || (cur->type == 't' && len) || (cur->type == 'p' && !regexec(&cur->re, line, 0, NULL, 0));
        if (cur->type == 'a' && !len && join > 1) { if (++blanks < join) num = 0; else blanks = 0; }
        else if (len) blanks = 0;
        if (num) {
            if (!strcmp(fmt, "ln")) printf("%-*ld%s", (int)width, n, sep);
            else if (!strcmp(fmt, "rz")) printf("%0*ld%s", (int)width, n, sep);
            else printf("%*ld%s", (int)width, n, sep);
            n += inc;
        } else printf("%*s", (int)(width + (long)strlen(sep)), "");
        puts(line);
    }
    release(f);
    return finish();
}
