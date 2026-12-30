#include "common.h"
#include <ftw.h>
static uid_t uid = (uid_t)-1; static gid_t gid = (gid_t)-1; static int nofollow;
static void apply(const char *p, int link) { if ((link ? lchown : chown)(p, uid, gid)) warn(p); }
static int visit(const char *p, const struct stat *s, int t, struct FTW *f) { (void)s; (void)f; (void)t; apply(p, 1); return 0; }
static gid_t group(const char *s) {
    struct group *g = getgrnam(s);
    return g ? g->gr_gid : (gid_t)number(s, "group");
}
int main(int argc, char **argv) {
    const char *slash = strrchr(argv[0], '/');
    int grp = !strcmp(slash ? slash + 1 : argv[0], "chgrp");
    prog = grp ? "chgrp" : "chown";
    int rec = 0, c;
    while ((c = getopt(argc, argv, "hRHLP")) != -1) { if (c == 'R') rec = 1; else if (c == 'h') nofollow = 1; else if (c == '?') return 2; }
    NEXT(argv, argc);
    if (argc < 2) die(2, "missing operand");
    char *owner = argv[0];
    if (grp) gid = group(owner);
    else {
        char *colon = strchr(owner, ':');
        if (colon) { *colon++ = 0; if (*colon) gid = group(colon); }
        if (*owner) { struct passwd *p = getpwnam(owner); uid = p ? p->pw_uid : (uid_t)number(owner, "user"); }
    }
    for (int i = 1; i < argc; i++) {
        if (rec) { if (nftw(argv[i], visit, 32, FTW_PHYS)) warn(argv[i]); }
        else apply(argv[i], nofollow);
    }
    return status;
}
