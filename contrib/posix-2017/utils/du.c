/* du: space used by files and directory trees. */
#include "common.h"
static int all, summary, kilo, follow_args, follow_all, one_fs;
typedef struct { dev_t d; ino_t i; } Seen;
static Seen *seen; static size_t nseen, cap;
static int already(const struct stat *s) {
    for (size_t k = 0; k < nseen; k++) if (seen[k].d == s->st_dev && seen[k].i == s->st_ino) return 1;
    if (nseen == cap) seen = xrealloc(seen, (cap = cap * 2 + 64) * sizeof *seen);
    seen[nseen++] = (Seen){s->st_dev, s->st_ino};
    return 0;
}
static void report(unsigned long long blocks, const char *path) { printf("%llu\t%s\n", kilo ? (blocks + 1) / 2 : blocks, path); }
static unsigned long long walk(const char *path, int depth, dev_t dev) {
    struct stat s;
    if ((follow_all || (follow_args && !depth)) ? stat(path, &s) : lstat(path, &s)) { warn(path); return 0; }
    if (one_fs && depth && s.st_dev != dev) return 0;
    if ((s.st_nlink > 1 || follow_all) && already(&s)) return 0;
    unsigned long long total = (unsigned long long)s.st_blocks;
    if (S_ISDIR(s.st_mode)) {
        DIR *d = opendir(path);
        if (!d) warn(path);
        else {
            struct dirent *e;
            while ((e = readdir(d))) {
                if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
                char *child = xrealloc(NULL, strlen(path) + strlen(e->d_name) + 2);
                sprintf(child, "%s%s%s", path, path[strlen(path) - 1] == '/' ? "" : "/", e->d_name);
                total += walk(child, depth + 1, s.st_dev);
                free(child);
            }
            closedir(d);
        }
    }
    if (!depth || (!summary && (all || S_ISDIR(s.st_mode)))) report(total, path);
    return total;
}
int main(int argc, char **argv) {
    prog = "du";
    int c;
    while ((c = getopt(argc, argv, "askxHL")) != -1) {
        if (c == 'a') all = 1; else if (c == 's') summary = 1; else if (c == 'k') kilo = 1; else if (c == 'x') one_fs = 1;
        else if (c == 'H') follow_args = 1; else if (c == 'L') follow_all = 1; else return 1;
    }
    if (optind == argc) argv[argc] = ".", argc++;
    for (int i = optind; i < argc; i++) {
        struct stat s;
        if (lstat(argv[i], &s)) { warn(argv[i]); continue; }
        walk(argv[i], 0, s.st_dev);
    }
    return finish();
}
