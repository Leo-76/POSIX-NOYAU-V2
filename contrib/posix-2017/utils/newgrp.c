/* newgrp: start a shell with another group. Needs to be installed setuid root to change groups. */
#include "common.h"
int main(int argc, char **argv) {
    prog = "newgrp";
    int i = 1, login = 0;
    if (i < argc && (!strcmp(argv[i], "-l") || !strcmp(argv[i], "-"))) login = 1, i++;
    struct passwd *u = getpwuid(getuid());
    if (!u) die(1, "unknown user");
    gid_t gid = u->pw_gid;
    if (i < argc) {
        struct group *g = getgrnam(argv[i]);
        if (!g && isdigit((unsigned char)*argv[i])) g = getgrgid((gid_t)atol(argv[i]));
        if (!g) warn(argv[i]);
        else {
            int member = g->gr_gid == u->pw_gid || g->gr_gid == getgid() || getuid() == 0;
            for (char **m = g->gr_mem; !member && *m; m++) member = !strcmp(*m, u->pw_name);
            if (!member) fprintf(stderr, "newgrp: %s: permission denied\n", argv[i]); else gid = g->gr_gid;
        }
    }
    /* on failure the shell is still started, with the group unchanged */
    if (setgid(gid)) warn("cannot change group");
    if (setuid(getuid())) die(1, "cannot drop privileges");
    const char *shell = *u->pw_shell ? u->pw_shell : "/bin/sh";
    const char *base = strrchr(shell, '/'); base = base ? base + 1 : shell;
    char name[256];
    snprintf(name, sizeof name, "%s%s", login ? "-" : "", base);
    if (login && chdir(u->pw_dir)) warn(u->pw_dir);
    execl(shell, name, (char *)NULL);
    die(126, "%s: %s", shell, strerror(errno));
}
