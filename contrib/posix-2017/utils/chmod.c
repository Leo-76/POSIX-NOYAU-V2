#include "mode.h"
#include <ftw.h>
static const char *spec;
static void apply(const char *p) {
    struct stat st;
    if (stat(p, &st)) { warn(p); return; }
    mode_t cur = st.st_mode & 07777;
    /* X needs to know about directories */
    mode_t m = parse_mode(spec, cur | (S_ISDIR(st.st_mode) && strchr(spec, 'X') ? 0100 : 0));
    if (chmod(p, m)) warn(p);
}
static int visit(const char *p, const struct stat *s, int t, struct FTW *f) { (void)s; (void)f; if (t != FTW_SL && t != FTW_SLN) apply(p); return 0; }
int main(int argc, char **argv) {
    prog = "chmod";
    int rec = 0, i = 1;
    for (; i < argc; i++) {                       /* "-w" is a mode, not an option */
        if (!strcmp(argv[i], "-R")) rec = 1;
        else if (!strcmp(argv[i], "--")) { i++; break; }
        else break;
    }
    if (argc - i < 2) die(2, "usage: chmod [-R] mode file...");
    spec = argv[i++];
    parse_mode(spec, 0);
    for (; i < argc; i++) {
        if (rec) { if (nftw(argv[i], visit, 32, FTW_PHYS)) warn(argv[i]); }
        else apply(argv[i]);
    }
    return status;
}
