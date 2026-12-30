/* fuser: list the processes that have a file open, as working directory, root, text or mapping. */
#include "common.h"
static int uflag, cflag;
static dev_t dev; static ino_t ino;
static int same(const char *path) {
    struct stat s;
    return !stat(path, &s) && s.st_dev == dev && (cflag || s.st_ino == ino);
}
int main(int argc, char **argv) {
    prog = "fuser";
    int c;
    while ((c = getopt(argc, argv, "cfu")) != -1) { if (c == 'u') uflag = 1; else if (c == 'c') cflag = 1; else if (c == '?') return 1; }
    if (optind == argc) die(1, "usage: fuser [-cfu] file...");
    for (int i = optind; i < argc; i++) {
        struct stat s;
        if (stat(argv[i], &s)) { warn(argv[i]); continue; }
        dev = s.st_dev; ino = s.st_ino;
        fprintf(stderr, "%s: ", argv[i]);
        DIR *proc = opendir("/proc");
        if (!proc) die(1, "cannot read /proc");
        struct dirent *e;
        while ((e = readdir(proc))) {
            if (!isdigit((unsigned char)e->d_name[0]) || atol(e->d_name) == getpid()) continue;
            char path[512], use[4] = ""; int n = 0, open_ = 0;
            snprintf(path, sizeof path, "/proc/%s/cwd", e->d_name); if (same(path)) use[n++] = 'c';
            snprintf(path, sizeof path, "/proc/%s/root", e->d_name); if (!cflag && same(path)) use[n++] = 'r';
            snprintf(path, sizeof path, "/proc/%s/exe", e->d_name); if (same(path)) open_ = 1;
            snprintf(path, sizeof path, "/proc/%s/fd", e->d_name);
            DIR *fds = opendir(path);
            if (fds) {
                struct dirent *f;
                while (!open_ && (f = readdir(fds))) {
                    char fp[800]; snprintf(fp, sizeof fp, "%s/%s", path, f->d_name);
                    if (f->d_name[0] != '.' && same(fp)) open_ = 1;
                }
                closedir(fds);
            }
            if (!n && !open_) continue;
            printf(" %s", e->d_name); fflush(stdout);
            use[n] = 0; fputs(use, stderr);
            if (uflag) {
                struct stat ps; snprintf(path, sizeof path, "/proc/%s", e->d_name);
                if (!stat(path, &ps)) { struct passwd *u = getpwuid(ps.st_uid); fprintf(stderr, "(%s)", u ? u->pw_name : "?"); }
            }
        }
        closedir(proc);
        fputc('\n', stderr);
    }
    return finish();
}
